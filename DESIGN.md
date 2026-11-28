# Gitlite 设计文档

## 一、总体结构

`main.cpp` 只负责解析命令行与通用检查，所有命令通过 `SomeObj` 转发给 `Repo`；
`Repo` 是仓库门面，把状态读写委托给四个协作类：

| 类 | 职责 | 源文件 |
|---|---|---|
| `ObjectStore` | 对象库：blob / commit 的写入、读取与复制 | `Objects.cpp` |
| `Refs` | HEAD、分支（含远程跟踪分支）、标签、远程地址 | `Refs.cpp` |
| `Index` | 暂存区（待添加、待删除） | `Index.cpp` |
| `IgnoreRules` | `.gitliteignore` 解析与匹配 | `IgnoreRules.cpp` |
| `Repo` | 各命令逻辑：提交图、检出、合并、diff | `RepoBasic/RepoCheckout/RepoMerge/RepoRemote/RepoDiff.cpp` |
| `FileList` | 基于 `stat` 的目录遍历（不依赖 `d_type`） | `FileList.cpp` |

每个命令都重新构造 `Repo`，从磁盘加载最新状态；命令之间不共享内存，因此不会出现
“内存里改了但没落盘”的状态不一致。

## 二、`.gitlite` 持久化布局

```text
.gitlite/
├── HEAD                     "ref: refs/heads/<branch>"
├── index                    暂存区
├── refs/
│   ├── heads/<branch>       提交 id
│   ├── tags/<tag>           提交 id
│   └── remotes/             预留目录（远程跟踪分支实际与普通分支共用 refs/heads）
├── remotes/<name>           远程仓库路径（原样保存，使用时相对当前目录解析）
└── objects/
    ├── blobs/xx/yyyyyy...   文件内容，xx 为 id 前两位
    └── commits/xx/yyyyyy... 提交对象
```

远程跟踪分支以 `origin/master` 这种带 `/` 的名字存放在 `refs/heads` 下，
从而与普通分支共享同一套解析、检出与状态显示逻辑。

### 序列化

`Commit` 的序列化是确定性的纯文本：

```text
commit
time <unix 时间戳>
msg <消息字节数>
<消息原文>
parents <父提交个数>
parent <id>
files <文件个数>
f <blob id> <文件名长度>
<文件名>
```

文件快照使用 `std::map`，天然按文件名有序，保证同一内容每次序列化得到相同字节序列，
因此同一提交在所有仓库中得到相同的 SHA-1 id（初始提交时间戳固定为 0、消息为
`initial commit`、无父提交、空快照）。

`index` 每行一条记录：`a\t<blob id>\t<文件名>` 表示待添加，`d\t<文件名>` 表示待删除；
写出时同样按文件名有序。

## 三、关键算法

### 1. revision 解析

顺序为：先精确匹配标签名（标签优先于 id 前缀），再按完整提交 id / 前缀在所有提交对象中
查找，多个匹配时取字典序最小者；找不到统一输出 `No commit with that id exists.`。

### 2. `status` 判定

- 分支：`refs/heads` 全量（含远程跟踪分支），当前分支前缀 `*`，按名字排序；
- 待添加 / 待删除：直接来自 `index`；
- 未暂存修改：对“当前提交跟踪的文件 ∪ 已暂存添加的文件”逐个比较工作区内容，
  分别输出 `(modified)` / `(deleted)`；已暂存删除的文件只出现在 Removed Files；
- 未跟踪：工作区普通文件，排除被跟踪（未暂存删除）与被暂存添加的文件，
  再按忽略规则过滤；但“当前提交跟踪、已暂存删除、随后又重新出现”的同名文件
  必须显示为未跟踪，即使它匹配忽略规则。

### 3. 检出与 reset 的复用

`checkout [branch]`、`reset`、快进合并都归结为同一个动作：
用目标快照覆盖工作区并删除当前提交跟踪而目标不跟踪的文件。
统一由 `applySnapshot(target, current)` 完成；调用前用 `untrackedInTheWay`
检查会被覆盖的路径是否存在未跟踪、未暂存、未被忽略的文件。
`checkout` 只移动 HEAD，`reset` 移动当前分支指针，快进移动分支指针并输出提示。

### 4. 合并

分割点：先收集当前分支头的全部祖先（沿所有父引用），再从给定分支头做广度优先搜索，
按父引用存储顺序入队，第一个落在当前祖先集合中的提交即为分割点。该规则对
criss-cross 历史同样确定。

逐路径比较三方版本（分割点 / 当前 / 给定），得到“写给定版本并暂存”“删除”“冲突”
“保持不变”四类动作；只对实际需要改变的路径做写入或删除，从而保留与本次合并无关的
未暂存修改。冲突文件整体替换为：

```text
<<<<<<< HEAD
<当前分支内容>
=======
<给定分支内容>
>>>>>>>
```

内容不以换行结尾时补一个换行，删除一侧视为空内容。随后创建双父合并提交
（消息 `Merged <given> into <current>.`），有冲突时额外向终端输出
`Encountered a merge conflict.`。

### 5. `diff` / `show`

按字节切行（只有 `\n` 是行分隔符，保留行内的 `\r`），用 LCS 动态规划生成编辑序列；
长度相同时优先删除旧行，以保证输出唯一。变更前后各保留 3 行上下文，间隔不超过 6 行的
变更合并进同一 hunk；hunk 头中的起始行号仅在对应侧行数为 0 时写 0。末行没有换行符时，
在该行后追加 `\ No newline at end of file`。

### 6. 远程

对象库复制为“目标不存在的对象才写入”，因此不会覆盖远程已有对象。
`push` 先判断远程分支头是否为本地头祖先，再用本地头更新远程分支；`fetch` 复制对象后
创建/更新 `<remote>/<branch>` 跟踪分支；`pull` 先 `fetch` 后 `merge`。

## 四、忽略规则

逐行解析：空行与 `#` 注释跳过；`!` 表示反选；行首 `/` 去掉；`*` `?` `\` 按通配符语义
实现（递归回溯匹配）；一条规则只作用于当前判断的文件，多条规则匹配时以最后一条为准。
已被跟踪或已暂存添加的文件不受忽略规则影响。

## 五、测试

在 WSL（Ubuntu 24.04，g++ 13.3，CMake 3.28）下：

```bash
rm -rf build && cmake -B build && cmake --build build
cd testing && python3 tester.py samples/*.in
```

77 个测试点全部通过，含 `Complement` 与两个 Bonus 类别（`remote` 15/15、`diff + show` 15/15）。
注意：`3-robust` 依赖大小写敏感的文件系统；在 Windows 的 `/mnt/c` 上运行会因
`Dev` / `dev` 落到同一个文件而失败，复制到 Linux 原生目录后即可通过。
