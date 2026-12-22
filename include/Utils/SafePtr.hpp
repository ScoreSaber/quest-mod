#pragma once

#include <beatsaber-hook/shared/safeptr.hpp>
#include "logging.hpp"

template <typename T>
using SafePtr = safe_ptr<T*, false>;

template <typename T>
using SafePtrUnity = safe_ptr<T*, true>;

template <class T>
struct SafeValueType {
#ifdef HAS_CODEGEN
    static_assert(i2c::type_check::value_type<T>, "Only use SafeValueType with value types!");
#endif
    SafeValueType() {}
    SafeValueType(const T& wrappableInstance) : internalHandle(SafePointerWrapper::New(wrappableInstance)) {}

    SafeValueType(SafeValueType&& other) = default;
    SafeValueType(const SafeValueType& other) : internalHandle(other.internalHandle) {}
    ~SafeValueType() {
        clear();
    }

    inline void clear() {
        if (!internalHandle) {
            return;
        }
        if (internalHandle.count() <= 1) {
            i2c::functions::initialize();
            if (!i2c::functions::has_gc_funcs) {
                throw i2c::trace_exception("Cannot use SafeValueType without GC functions!");
            }
            i2c::functions::gc_free_fixed(internalHandle.get());
        }
        internalHandle = nullptr;
    }

    inline void emplace(const T& other) {
        clear();
        internalHandle = SafePointerWrapper::New(other);
    }

    inline SafeValueType<T>& operator=(const T& other) {
        emplace(other);
        return *this;
    }

    inline bool isHandleValid() const noexcept {
        return static_cast<bool>(internalHandle);
    }

    operator bool() const noexcept {
        return isHandleValid();
    }

    [[nodiscard]] T& operator*() {
        if (internalHandle) return internalHandle->instance;
        throw i2c::trace_exception("A SafeValueType<T> instance is holding a null handle!");
    }

    [[nodiscard]] const T& operator*() const {
        if (internalHandle) return internalHandle->instance;
        throw i2c::trace_exception("A SafeValueType<T> instance is holding a null handle!");
    }

    [[nodiscard]] T* const operator->() const {
        if (internalHandle) return &internalHandle->instance;
        throw i2c::trace_exception("A SafeValueType<T> instance is holding a null handle!");
    }

    [[nodiscard]] explicit operator T* const() const {
        if (internalHandle) return &internalHandle->instance;
        throw i2c::trace_exception("A SafeValueType<T> instance is holding a null handle!");
    }

   private:
    struct SafePointerWrapper {
        static SafePointerWrapper* New(const T& instance) {
            i2c::functions::initialize();
            static constexpr auto sz = sizeof(SafePointerWrapper);
            if (!i2c::functions::has_gc_funcs) {
                throw i2c::trace_exception("Cannot use a SafeValueType this early/without GC functions!");
            }
            auto* wrapper = reinterpret_cast<SafePointerWrapper*>(i2c::functions::gc_alloc_fixed(sz));
            CRASH_UNLESS(wrapper);
            wrapper->instance = instance;
            return wrapper;
        }
        SafePointerWrapper() = delete;
        ~SafePointerWrapper() = delete;
        T instance;
    };
    i2c::detail::count_ptr<SafePointerWrapper> internalHandle;
};