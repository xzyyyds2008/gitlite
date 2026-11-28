#include "../include/SomeObj.h"

#include "../include/Repo.h"

// main.cpp 的命令门面：所有逻辑都在 Repo 及其协作类中实现。
// 每个命令重新构造一个 Repo，从磁盘读取最新状态，命令之间不共享内存。

SomeObj::SomeObj() {}

void SomeObj::init() { Repo().init(); }

void SomeObj::add(const std::string& filename) { Repo().add(filename); }

void SomeObj::commit(const std::string& message) { Repo().commit(message); }

void SomeObj::rm(const std::string& filename) { Repo().rm(filename); }

void SomeObj::log() { Repo().log(); }

void SomeObj::globalLog() { Repo().globalLog(); }

void SomeObj::listTags() { Repo().listTags(); }

void SomeObj::tag(const std::string& name) { Repo().tag(name); }

void SomeObj::tag(const std::string& name, const std::string& revision) {
    Repo().tag(name, revision);
}

void SomeObj::status() { Repo().status(); }

void SomeObj::checkoutBranch(const std::string& branch) { Repo().checkoutBranch(branch); }

void SomeObj::checkoutFile(const std::string& filename) { Repo().checkoutFile(filename); }

void SomeObj::checkoutFileInCommit(const std::string& revision, const std::string& filename) {
    Repo().checkoutFileInCommit(revision, filename);
}

void SomeObj::branch(const std::string& name) { Repo().branch(name); }

void SomeObj::rmBranch(const std::string& name) { Repo().rmBranch(name); }

void SomeObj::reset(const std::string& revision) { Repo().reset(revision); }

void SomeObj::merge(const std::string& branch) { Repo().merge(branch); }

void SomeObj::addRemote(const std::string& name, const std::string& path) {
    Repo().addRemote(name, path);
}

void SomeObj::rmRemote(const std::string& name) { Repo().rmRemote(name); }

void SomeObj::push(const std::string& name, const std::string& branch) {
    Repo().push(name, branch);
}

void SomeObj::fetch(const std::string& name, const std::string& branch) {
    Repo().fetch(name, branch);
}

void SomeObj::pull(const std::string& name, const std::string& branch) {
    Repo().pull(name, branch);
}

void SomeObj::diff() { Repo().diff(); }

void SomeObj::diffWithCommit(const std::string& revision) { Repo().diffWithCommit(revision); }

void SomeObj::diffBetween(const std::string& rev1, const std::string& rev2) {
    Repo().diffBetween(rev1, rev2);
}

void SomeObj::show() { Repo().show(); }

void SomeObj::show(const std::string& revision) { Repo().show(revision); }
