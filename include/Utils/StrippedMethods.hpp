#pragma once

#include <beatsaber-hook/shared/utils/typedefs.h>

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