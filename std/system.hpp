#pragma once
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <spawn.h>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <crt_externs.h>
#else
extern char **environ;
#endif

struct ManaExit {
  int status;
};
inline std::vector<std::string> mana_arguments;
inline std::string mana_fn_fs_read(const std::string &path) {
  std::ifstream file(path, std::ios::binary);
  if (!file)
    throw std::runtime_error("cannot read " + path);
  std::ostringstream contents;
  contents << file.rdbuf();
  if (file.bad())
    throw std::runtime_error("read failed: " + path);
  return contents.str();
}
inline void mana_fn_fs_write(const std::string &path,
                             const std::string &contents) {
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  if (!file)
    throw std::runtime_error("cannot write " + path);
  file.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  file.close();
  if (!file)
    throw std::runtime_error("write failed: " + path);
}
inline bool mana_fn_fs_exists(const std::string &path) {
  return std::filesystem::is_regular_file(path);
}
inline void mana_fn_fs_mkdir(const std::string &path) {
  if (!path.empty())
    std::filesystem::create_directories(path);
}
inline std::string mana_fn_path_parent(const std::string &path) {
  return std::filesystem::path(path).parent_path().string();
}
inline std::string mana_fn_path_join(const std::string &left,
                                     const std::string &right) {
  return (std::filesystem::path(left) / right).string();
}
inline std::string mana_fn_path_absolute(const std::string &path) {
  return std::filesystem::weakly_canonical(std::filesystem::absolute(path))
      .string();
}
inline std::string mana_fn_path_stem(const std::string &path) {
  return std::filesystem::path(path).stem().string();
}
inline std::vector<std::string> mana_fn_process_args() {
  return mana_arguments;
}
inline std::string mana_fn_process_sysroot() {
  const char *root = std::getenv("MANA_HOME");
  return root && *root ? root : MANA_SYSROOT;
}
inline std::string mana_fn_process_platform() {
#if defined(__APPLE__)
  return "macos";
#elif defined(__linux__)
  return "linux";
#else
  return "unix";
#endif
}
inline void mana_fn_process_error(const std::string &message) {
  std::cerr << message << '\n';
}
[[noreturn]] inline void mana_fn_process_exit(int64_t status) {
  if (status < 0 || status > 255)
    throw std::runtime_error("exit status out of range");
  throw ManaExit{static_cast<int>(status)};
}
inline int64_t mana_fn_process_run(const std::vector<std::string> &args) {
  if (args.empty() || args[0].empty())
    throw std::runtime_error("empty process command");
  std::vector<char *> argv;
  for (const auto &arg : args) {
    if (arg.find('\0') != std::string::npos)
      throw std::runtime_error("NUL in process argument");
    argv.push_back(const_cast<char *>(arg.c_str()));
  }
  argv.push_back(nullptr);
  pid_t child;
#ifdef __APPLE__
  char **environment = *_NSGetEnviron();
#else
  char **environment = environ;
#endif
  int error =
      posix_spawnp(&child, argv[0], nullptr, nullptr, argv.data(), environment);
  if (error != 0)
    throw std::runtime_error(args[0] + ": " + std::strerror(error));
  int status = 0;
  while (waitpid(child, &status, 0) < 0) {
    if (errno != EINTR)
      throw std::runtime_error("cannot wait for process");
  }
  if (WIFEXITED(status))
    return WEXITSTATUS(status);
  if (WIFSIGNALED(status))
    return 128 + WTERMSIG(status);
  throw std::runtime_error("unknown process exit status");
}
inline int mana_start(int argc, char **argv, void (*entry)()) {
  try {
    for (int index = 0; index < argc; ++index)
      mana_arguments.emplace_back(argv[index]);
    entry();
    return 0;
  } catch (const ManaExit &exit) {
    return exit.status;
  } catch (const std::exception &error) {
    std::cerr << "mana: " << error.what() << '\n';
    return 1;
  }
}
