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

template <class Result>
Result mana_io_failure(const std::string &operation, const std::string &path, int code) {
    using Failure = typename Result::mana_case_Err;
    using Error = decltype(Failure::v_error);
    if (code == ENOENT) {
        return Result{Failure{Error{typename Error::mana_case_NotFound{path}}}};
    }
    if (code == EACCES || code == EPERM) {
        return Result{Failure{Error{typename Error::mana_case_PermissionDenied{path}}}};
    }
    if (code == EINVAL) {
        return Result{Failure{
            Error{typename Error::mana_case_InvalidInput{operation + ": " + std::strerror(code)}}}};
    }
    return Result{Failure{
        Error{typename Error::mana_case_Failure{operation, path, code, std::strerror(code)}}}};
}

template <class Result> Result mana_fn_fs_read(const std::string &path) {
    if (path.find('\0') != std::string::npos) {
        return mana_io_failure<Result>("read", path, EINVAL);
    }
    errno = 0;
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return mana_io_failure<Result>("read", path, errno ? errno : EIO);
    }
    std::ostringstream contents;
    contents << file.rdbuf();
    if (file.bad()) {
        return mana_io_failure<Result>("read", path, EIO);
    }
    return Result{typename Result::mana_case_Ok{contents.str()}};
}

template <class Result>
Result mana_fn_fs_write(const std::string &path, const std::string &contents) {
    if (path.find('\0') != std::string::npos) {
        return mana_io_failure<Result>("write", path, EINVAL);
    }
    errno = 0;
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        return mana_io_failure<Result>("write", path, errno ? errno : EIO);
    }
    file.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    file.close();
    if (!file) {
        return mana_io_failure<Result>("write", path, EIO);
    }
    return Result{typename Result::mana_case_Ok{}};
}

template <class Result> Result mana_fn_fs_exists(const std::string &path) {
    if (path.find('\0') != std::string::npos) {
        return mana_io_failure<Result>("stat", path, EINVAL);
    }
    std::error_code error;
    bool exists = std::filesystem::is_regular_file(path, error);
    if (error && error != std::errc::no_such_file_or_directory) {
        return mana_io_failure<Result>("stat", path, error.value());
    }
    return Result{typename Result::mana_case_Ok{exists}};
}

template <class Result> Result mana_fn_fs_mkdir(const std::string &path) {
    if (path.find('\0') != std::string::npos) {
        return mana_io_failure<Result>("mkdir", path, EINVAL);
    }
    std::error_code error;
    if (!path.empty()) {
        std::filesystem::create_directories(path, error);
    }
    if (error) {
        return mana_io_failure<Result>("mkdir", path, error.value());
    }
    return Result{typename Result::mana_case_Ok{}};
}

inline std::string mana_fn_path_parent(const std::string &path) {
    return std::filesystem::path(path).parent_path().string();
}

inline std::string mana_fn_path_join(const std::string &left, const std::string &right) {
    return (std::filesystem::path(left) / right).string();
}

template <class Result> Result mana_fn_path_absolute(const std::string &path) {
    if (path.find('\0') != std::string::npos) {
        return mana_io_failure<Result>("resolve", path, EINVAL);
    }
    std::error_code error;
    auto absolute = std::filesystem::absolute(path, error);
    if (!error) {
        absolute = std::filesystem::weakly_canonical(absolute, error);
    }
    if (error) {
        return mana_io_failure<Result>("resolve", path, error.value());
    }
    return Result{typename Result::mana_case_Ok{absolute.string()}};
}

inline std::string mana_fn_path_stem(const std::string &path) {
    return std::filesystem::path(path).stem().string();
}

inline std::vector<std::string> mana_fn_process_args() {
    return mana_arguments;
}

inline std::string mana_fn_process_sysroot() {
    const char *root = std::getenv("MANA_HOME");
    return root && *root ? root : ".";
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
    if (status < 0 || status > 255) {
        throw std::runtime_error("exit status out of range");
    }
    throw ManaExit{static_cast<int>(status)};
}

template <class Result> Result mana_fn_process_run(const std::vector<std::string> &args) {
    if (args.empty() || args[0].empty()) {
        return mana_io_failure<Result>("spawn", "", EINVAL);
    }
    std::vector<char *> argv;
    for (const auto &arg : args) {
        if (arg.find('\0') != std::string::npos) {
            return mana_io_failure<Result>("spawn", args[0], EINVAL);
        }
        argv.push_back(const_cast<char *>(arg.c_str()));
    }
    argv.push_back(nullptr);
    pid_t child;
#ifdef __APPLE__
    char **environment = *_NSGetEnviron();
#else
    char **environment = environ;
#endif
    int error = posix_spawnp(&child, argv[0], nullptr, nullptr, argv.data(), environment);
    if (error != 0) {
        return mana_io_failure<Result>("spawn", args[0], error);
    }
    int status = 0;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) {
            return mana_io_failure<Result>("wait", args[0], errno);
        }
    }
    if (WIFEXITED(status)) {
        return Result{typename Result::mana_case_Ok{WEXITSTATUS(status)}};
    }
    if (WIFSIGNALED(status)) {
        return Result{typename Result::mana_case_Ok{128 + WTERMSIG(status)}};
    }
    return mana_io_failure<Result>("wait", args[0], EIO);
}

inline int mana_start(int argc, char **argv, void (*entry)()) {
    try {
        for (int index = 0; index < argc; ++index) {
            mana_arguments.emplace_back(argv[index]);
        }
        entry();
        return 0;
    } catch (const ManaExit &exit) {
        return exit.status;
    } catch (const std::exception &error) {
        std::cerr << "mana: " << error.what() << '\n';
        return 1;
    }
}
