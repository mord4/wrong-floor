#pragma once

enum class ObjectKind { Fuse, Chair, Body };

class GameObject
{
  public:
    virtual ~GameObject() = default;
    float x() const { return positionX; }
    float z() const { return positionZ; }
    float yaw() const { return rotation; }
    virtual ObjectKind kind() const = 0;
    virtual float collisionRadius() const = 0;
    virtual bool canInteract() const { return false; }

  protected:
    GameObject(float x = 0, float z = 0, float yaw = 0) : positionX(x), positionZ(z), rotation(yaw)
    {
    }

  private:
    float positionX;
    float positionZ;
    float rotation;
};

class Chair final : public GameObject
{
  public:
    Chair(float x, float z, float yaw) : GameObject(x, z, yaw) {}
    ObjectKind kind() const override { return ObjectKind::Chair; }
    float collisionRadius() const override { return 0.34f; }
};

class Body final : public GameObject
{
  public:
    enum class Pose { Lying, AgainstWall, OnChair };
    Body(float x, float z, float yaw, Pose pose) : GameObject(x, z, yaw), restingPose(pose) {}
    ObjectKind kind() const override { return ObjectKind::Body; }
    float collisionRadius() const override { return 0.32f; }
    Pose pose() const { return restingPose; }

  private:
    Pose restingPose;
};
