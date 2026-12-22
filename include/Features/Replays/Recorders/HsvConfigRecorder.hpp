#pragma once
#include <System/Object.hpp>

#include <custom-types/shared/macros.hpp>
#include <lapiz/shared/macros.hpp>
#include <vector>

DECLARE_CLASS_CODEGEN(ScoreSaber::ReplaySystem::Recorders, HsvConfigRecorder, System::Object) {
    DECLARE_CTOR(ctor);
public:
    std::vector<char> Export();
};
