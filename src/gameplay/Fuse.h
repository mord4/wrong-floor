#pragma once

enum class FuseState { OnFloor, Carried, Installed };

struct Fuse {
    float x;
    float z;
    FuseState state = FuseState::OnFloor;
};
