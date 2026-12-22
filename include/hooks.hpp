#pragma once

#include <beatsaber-hook/shared/hooking.hpp>
#include "logging.hpp"
#include <vector>

class Hooks
{
  private:
    inline static std::vector<void (*)(decltype(::ScoreSaber::Logging::Logger) const&)> installFuncs;

  public:
    static void AddInstallFunc(void (*installFunc)(decltype(::ScoreSaber::Logging::Logger) const&))
    {
        installFuncs.push_back(installFunc);
    }

    static inline void InstallHooks()
    {
        for (auto& func : installFuncs)
            func(::ScoreSaber::Logging::Logger);
    }
};

#define AUTO_INSTALL(name_)                                                                            \
    struct Auto_Hook_##name_                                                                           \
    {                                                                                                  \
        Auto_Hook_##name_()                                                                            \
        {                                                                                              \
            ::Hooks::AddInstallFunc([](auto const& logger) { ::i2c::install_hook<hook_##name_>(logger); }); \
        }                                                                                              \
    };                                                                                                 \
    static Auto_Hook_##name_ Auto_Hook_Instance_##name_;

#define AUTO_INSTALL_ORIG(name_)                                                                            \
    struct Auto_Hook_##name_                                                                                \
    {                                                                                                       \
        Auto_Hook_##name_()                                                                                 \
        {                                                                                                   \
            ::Hooks::AddInstallFunc([](auto const& logger) { ::i2c::install_hook_orig<hook_##name_>(logger); }); \
        }                                                                                                   \
    };                                                                                                      \
    static Auto_Hook_##name_ Auto_Hook_Instance_##name_;

#define MAKE_AUTO_HOOK_MATCH(name_, mPtr, retval, ...)                                                                        \
    struct BS_HOOK_HIDDEN hook_##name_                                                                                        \
    {                                                                                                                         \
        static constexpr auto cast_test = []<typename T>() { return requires { static_cast<T>(mPtr); }; };                    \
        using func_t = retval (*)(__VA_ARGS__);                                                                               \
        using cast_t = ::i2c::detail::method_check<cast_test, func_t>::type;                                                  \
        static_assert(cast_test.operator()<cast_t>(), "Hook method signature does not match!");                               \
        static_assert(::i2c::detail::match_hookable<static_cast<cast_t>(mPtr)>, "Method cannot be hooked!");                  \
        __INTERNAL_HOOK_STRUCT(name_, ::i2c::metadata_getter<static_cast<cast_t>(mPtr)>::method_info(), retval, __VA_ARGS__)  \
    };                                                                                                                        \
    AUTO_INSTALL(name_)                                                                                                       \
    retval hook_##name_::hook_m_##name_(__VA_ARGS__)

#define MAKE_AUTO_HOOK_ORIG_MATCH(name_, mPtr, retval, ...)                                                                   \
    struct BS_HOOK_HIDDEN hook_##name_                                                                                        \
    {                                                                                                                         \
        static constexpr auto cast_test = []<typename T>() { return requires { static_cast<T>(mPtr); }; };                    \
        using func_t = retval (*)(__VA_ARGS__);                                                                               \
        using cast_t = ::i2c::detail::method_check<cast_test, func_t>::type;                                                  \
        static_assert(cast_test.operator()<cast_t>(), "Hook method signature does not match!");                               \
        static_assert(::i2c::detail::match_hookable<static_cast<cast_t>(mPtr)>, "Method cannot be hooked!");                  \
        __INTERNAL_HOOK_STRUCT(name_, ::i2c::metadata_getter<static_cast<cast_t>(mPtr)>::method_info(), retval, __VA_ARGS__)  \
    };                                                                                                                        \
    AUTO_INSTALL_ORIG(name_)                                                                                                  \
    retval hook_##name_::hook_m_##name_(__VA_ARGS__)
