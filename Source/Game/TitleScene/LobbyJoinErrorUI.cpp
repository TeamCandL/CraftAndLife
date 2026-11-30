#include "LobbyJoinErrorUI.h"
#include <Game/Manager/SessionManager.h>
#include <Game/UI/TextObject.h>

void LobbyJoinErrorUI::Start()
{
	image.texture = texture;
	FontLoadConfig config;
	config.fontSize = 32;
	Resource<ResourceType::Font> font{ config };

	errorText = GetScene().Instantiate<TextObject>(Vec2{ 420, 606 }, Vec2{ 1080, 135 }, 3, font);
	Hide();
	isInitialized = true;
}

void LobbyJoinErrorUI::Update()
{
	SessionManager& session       = Get<SessionManager>();
	const InSessionStatus& status = session.RefStatus();

	if (!status.joinErrorTypes.empty())
	{
		// エラー内容に応じてメッセージを設定
		SetErrorText(status.joinErrorTypes);

		Show();

		// 表示済みなのでクリア
		session.ResetJoinError();
	}

	ImGuiIO& io = ImGui::GetIO();
	if (target.isPressedThisFrame && !io.WantCaptureMouse)
	{
		Hide();
	}
}

bool LobbyJoinErrorUI::IsShow()
{
	return transform.scale.x > 0.0f;
}

void LobbyJoinErrorUI::Show()
{
	transform.scale                   = IMAGE_SIZE;
	Get<UITransform>(errorText).scale = Vec2{ 1080, 135 };
	Get<UIText>(errorText).color      = Color{ 1.0f, 1.0f, 1.0f, 1.0f };
}

void LobbyJoinErrorUI::Hide()
{
	transform.scale = Vec2::Zero();

	if (isInitialized)
	{
		Get<TextObject>(errorText).SetContent("");
		// Get<UITransform>(errorText).scale = Vec2{ 1080, 135 };
	}
}

void LobbyJoinErrorUI::SetErrorText(
    const std::vector<int32_t>& errors)
{
	std::string message;

	for (const int32_t error : errors)
	{
		// 2件目以降なら改行
		if (!message.empty())
		{
			message += "\n";
		}

		switch (static_cast<JoinError>(error))
		{
		case JoinError::NameDuplicate:
			message += "そのプレイヤー名は既に使用されています\n";
			break;

		case JoinError::LobbyFull:
			message += "ロビーが満員です\n";
			break;

		default:
			break;
		}
	}

	// ここでテキストUIにメッセージを設定する
	Get<TextObject>(errorText).SetContent(message);
}
