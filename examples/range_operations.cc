// Demonstrates the C++ APIs added for COP290 Assignment 3.
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "leveldb/db.h"

namespace {
bool Check(const leveldb::Status& status) {
  if (status.ok()) return true;
  std::cerr << status.ToString() << '\n';
  return false;
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "Usage: range_operations <disposable-database-directory>\n";
    return 1;
  }

  leveldb::Options options;
  options.create_if_missing = true;
  options.error_if_exists = true;
  leveldb::DB* raw_db = nullptr;
  if (!Check(leveldb::DB::Open(options, argv[1], &raw_db))) return 1;
  std::unique_ptr<leveldb::DB> db(raw_db);

  leveldb::WriteOptions writes;
  writes.sync = true;
  if (!Check(db->Put(writes, "user:001", "Ada")) ||
      !Check(db->Put(writes, "user:002", "Grace")) ||
      !Check(db->Put(writes, "user:003", "Edsger"))) {
    return 1;
  }

  std::vector<std::pair<std::string, std::string>> rows;
  if (!Check(db->Scan(leveldb::ReadOptions(), "user:001", "user:003", &rows))) {
    return 1;
  }
  for (const auto& row : rows) {
    std::cout << row.first << " = " << row.second << '\n';
  }

  if (!Check(db->DeleteRange(writes, "user:001", "user:003"))) return 1;
  if (!Check(db->Scan(leveldb::ReadOptions(), "user:001", "user:003", &rows))) {
    return 1;
  }
  if (!rows.empty()) {
    std::cerr << "Expected an empty range after DeleteRange\n";
    return 1;
  }

  return Check(db->ForceFullCompaction()) ? 0 : 1;
}
