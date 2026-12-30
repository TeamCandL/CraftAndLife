#pragma once
#include "../INetworkMessage.h"

/// @brief 通信プロトコル
namespace Protocol
{
	/// @brief プロトコル : エンティティを拾うリクエスト
	struct EntityPickRequest : INetworkMessage
	{
		ProtocolType GetProtocolType() const override
		{
			return ProtocolType::EntityPickRequest;
		}

		void LoadMembers(
		    MessageRegistry& _registry) override
		{
			_registry.AddMember(entityId).AddMember(positionX).AddMember(positionY).AddMember(positionZ);
		}

		uint8_t GetChannel() const override
		{
			return 0;
		}
		ENetSendMode GetSendMode() const override
		{
			return ENetSendMode::Reliable;
		}

		int32_t entityId{};
		float positionX{};
		float positionY{};
		float positionZ{};
	};
}  // namespace Protocol