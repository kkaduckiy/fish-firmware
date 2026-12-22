#pragma once
#include "../supervisor/supervisor.hpp"
#include <filesystem>
namespace fish::host {
// POSIX host fixture only, private directory, single writer, atomic full snapshot.
// No MCU/NVS driver or rollback to an older generation.
class FileStore final : public Store {
 public:
  explicit FileStore(std::filesystem::path);
  ~FileStore() override;
  FileStore(const FileStore&)=delete;
  FileStore& operator=(const FileStore&)=delete;
  bool provision(const Snapshot&);
  bool load(Snapshot&) override;
  bool commit(const Snapshot&) override;
 private:
  std::filesystem::path dir_,data_,next_;
  int lock_{-1};
  bool valid_{},provisioned_{};
  bool write(const Snapshot&);
};
}
