#pragma once
#include <Game/Game.h>

struct EffectObjectData
{
	EffectObjectData(const fs::path& _effectFilePath);
	EffectObjectData(const fs::path& _effectFilePath, const Vec3& _position);
	EffectObjectData(const fs::path& _effectFilePath, const Vec3& _position, const Quaternion& _rotate);
	EffectObjectData(const fs::path& _effectFilePath, const GameObject& _parent);

	Resource<Effect> effect{};
	Component<Transform> transform{};
	Component<EffectPlayer> effectPlayer{};
};

/// @brief エフェクトを再生するオブジェクト
struct EffectObject : ObjectBase<EffectObjectData>
{
	using ObjectBase<EffectObjectData>::ObjectBase;
	void Update() override;
	void Start() override;
	void Play();
	void OnDestroy() override;
	void Stop();
};

/// @brief 一度だけ再生されて、その後破棄されるエフェクトオブジェクト
struct OnceEffectObject : EffectObject
{
	using EffectObject::EffectObject;
	void Start() override;
	void Update() override;
};

/// @brief 親のTransformが破棄されると、一緒に破棄されるエフェクトオブジェクト
struct AttachedLoopEffectObject : EffectObject
{
	using EffectObject::EffectObject;
	void Start() override;
	void Update() override;
};