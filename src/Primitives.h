#pragma once

#include <memory>

#include "Mesh.h"
#include "Texture.h"

namespace Primitives
{
// Unit floor quad in the XZ plane (y = 0), normal +Y.
Mesh makeFloor(const std::shared_ptr<Texture>& texture);

// Unit wall quad in the XY plane, normal +Z.
Mesh makeWall(const std::shared_ptr<Texture>& texture);
} // namespace Primitives
