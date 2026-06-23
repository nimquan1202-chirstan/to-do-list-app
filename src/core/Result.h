#pragma once

#include <string>
#include <utility>

enum class ErrorCode {
    None = 0,
    ValidationError,
    NotFound,
    IOError,
    Unknown
};

inline std::string toString(ErrorCode c) {
    switch (c) {
        case ErrorCode::None: return "None";
        case ErrorCode::ValidationError: return "ValidationError";
        case ErrorCode::NotFound: return "NotFound";
        case ErrorCode::IOError: return "IOError";
        case ErrorCode::Unknown: return "Unknown";
    }
    return "Unknown";
}

template<typename T>
struct Result {
    bool ok = false;
    ErrorCode code = ErrorCode::Unknown;
    std::string message;
    T value;

    static Result<T> success(T v) {
        Result<T> r;
        r.ok = true;
        r.code = ErrorCode::None;
        r.message = "";
        r.value = std::move(v);
        return r;
    }

    static Result<T> fail(ErrorCode c, std::string msg) {
        Result<T> r;
        r.ok = false;
        r.code = c;
        r.message = std::move(msg);
        return r;
    }
};

template<>
struct Result<void> {
    bool ok = false;
    ErrorCode code = ErrorCode::Unknown;
    std::string message;

    static Result<void> success() {
        Result<void> r;
        r.ok = true;
        r.code = ErrorCode::None;
        r.message = "";
        return r;
    }

    static Result<void> fail(ErrorCode c, std::string msg) {
        Result<void> r;
        r.ok = false;
        r.code = c;
        r.message = std::move(msg);
        return r;
    }
};
