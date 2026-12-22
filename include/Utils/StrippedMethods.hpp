#pragma once
#include <beatsaber-hook/shared/arrayw.hpp>
#include <beatsaber-hook/shared/stringw.hpp>
#include <beatsaber-hook/shared/types.hpp>

namespace StrippedMethods {
    namespace UnityEngine {
        namespace Application {
            void OpenURL(StringW url);
        } // namespace Application
    } // namespace UnityEngine
    namespace System {
        namespace IO {
            namespace Path {
                ArrayW<char16_t> GetInvalidFileNameChars();
            }
        }
    }
} // namespace StrippedMethods