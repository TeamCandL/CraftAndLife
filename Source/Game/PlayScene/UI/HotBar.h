#pragma once
#include <Game/Game.h>
#include <Game/PlayScene/ItemSystem.h>

/// @brief スロットに格納されるアイテムの個数のデータ
struct SlotItemCountData
{
	Component<UITransform> transform{};
	Component<UIText> text{};
};
/// @brief スロットに格納されるアイテムの個数
struct SlotItemCount : ObjectBase<SlotItemCountData>
{
	using ObjectBase<SlotItemCountData>::ObjectBase;
};

/// @brief スロットに格納されるアイテムのデータ
struct SlotItemData
{
	ItemId id{ 0 };
	int count{ 0 };

	Component<UITransform> transform{};  ///< アイテム画像の描画位置
	Component<UIImage> image{};          ///< アイテムの画像
	GameObject objItemCount{};           ///< アイテム個数のテキスト
};
/// @brief スロットに格納されるアイテム
struct SlotItem : ObjectBase<SlotItemData>
{
	using ObjectBase<SlotItemData>::ObjectBase;
	/// @brief スロットの中身を空にする
	void Reset();
};

/// @brief  ホットバー内の個々のスロットのデータ
struct SlotData
{
	/// @brief
	/// @param _textureResource スロットの画像
	SlotData(
	    const Resource<Texture> _textureResource) :
	    image{ _textureResource }
	{
	}

	Component<UITransform> transform{};  ///< スロット
	Component<UIImage> image{};          ///< スロットの画像
	GameObject slotItem{};               ///<  スロット内のアイテムのオブジェクト
	bool selected{ false };              ///< スロットが選択されているか否か
};
/// @brief  ホットバー内の個々のスロット
struct Slot : ObjectBase<SlotData>
{
	using ObjectBase<SlotData>::ObjectBase;

	/// @brief ワールド行列を計算。ゲームループによる更新順番に左右されず、ホットバー側で計算するために使っている
	void CalculateUIWorld();
};

/// @brief ホットバーの管理、UI描画を行うクラスのデータ
struct HotBarData
{

	Resource<Texture> panelTexture{ "Image/UI/slot_panel.png" };  ///< パネルの画像リソース

	Resource<Texture> slotEmptyTexture{ "Image/UI/slot_empty.png" };  ///< 非選択時のスロット画像

	Resource<Texture> slotSelectedTexture{ "Image/UI/slot_selected.png" };  ///< 選択時のスロット画像

	Resource<Audio> moveHotbarSlotSE{ "BGM_SE/Move Hotbar Slot.mp3" };  ///< ホットスロット移動音

	Component<UITransform> transform{ Vec2{ 1417, 908 }, Vec2{ 461, 128 } };  ///< パネルのトランスフォーム

	Component<UIImage> image{ panelTexture };  ///< パネルの画像

	static constexpr int SLOT_COUNT{ 4 };  ///< スロット数
	std::array<GameObject, 4> slots{};     ///< スロット
	int currentSlotIdx{ 0 };               ///< 現在選択されているスロットのインデックス

	Vec2 leftSlotCenter{ 67, 64 };  ///< 左のスロットの中心座標(パネルとの相対座標)

	int slotEmptyImageExtents{ 90 };  ///< 非選択時のスロット画像のサイズ

	int slotSelectedImageExtents{ 110 };  ///< 選択時のスロット画像のサイズ

	int slotMargin{ 18 };  ///< スロット画像間の隙間

	Vec2 leftSlotItemCountBegin{ 67, 58 };                  ///< 左のスロットのアイテム数の座標(パネルとの相対座標)
	std::function<void()> onChangeSelectedItem{ nullptr };  ///< 選択中のアイテムが切り替わった際に呼ばれるコールバック
};

/// @brief ホットバーの管理、UI描画を行うクラス
struct HotBar : ObjectBase<HotBarData>
{
	/// @brief 開始処理
	void Start() override;
	/// @brief 更新処理
	void Update() override;
	/// @brief スロットの動作を更新
	void UpdateSlot();

	/// @brief スロットのフォーカスを右に進める
	void MoveFocusToRight();
	/// @brief スロットのフォーカスを左に進める
	void MoveFocusToLeft();
	/// @brief 現在選択中のスロットのアイテムを返す
	/// @return
	ItemId GetSelectedItemId();
	/// @brief 選択中のアイテムを削除できるか否か返す
	/// @param _count 削除数
	/// @return 削除できるならtrue、できないならfalse
	bool CanRemoveSelectedItem(int _count = 1);
	/// @brief 選択中のアイテムを削除する
	/// @param _count 削除する数
	void RemoveSelectedItem(int _count = 1);
	/// @brief 消費アイテム(または矢)のIDを返す
	/// @return
	ItemId GetConsumableItemId();
	/// @brief 消費アイテム(または矢)を、指定された個数だけ除外できるか判定
	/// @param _count 指定するアイテム数
	/// @return
	bool CanRemoveConsumableItem(int _count = 1);
	/// @brief
	/// 消費アイテム(または矢)を、指定された個数だけ除外。足りない場合は一つも除外されない。個数が0になった場合、スロットは空になる。
	/// @param _count
	void RemoveConsumableItem(int _count = 1);
	/// @brief ホットバーにアイテムの追加を試みる。アイテムの種類に応じて、どのスロットに入れるかは自動で決める
	/// @param _id
	/// @return 追加できた場合はtrue
	bool TrySetItem(ItemId _id, int _count = 1);

	/// @brief スロットに存在するアイテムと、引数のアイテムを入れ替える。
	/// @param _newItemId
	/// @param _slotItemType
	/// @return もともとスロットにあったアイテムのID。入れ替えに失敗した場合、空のアイテムIDを返す
	bool SwapWeaponItem(ItemId& _oldItemId, ItemId _newItemId, int _count = 1);
	/// @brief 消費アイテムを交換する
	/// @param _oldItemStack 交換する前の、もともとスロットにあったアイテム(参照型)
	/// @param _newItemId 交換したいアイテム
	/// @return 交換に成功したらtrue、失敗したらfalse
	bool SwapConsumableItem(ItemStack& _oldItemStack, ItemId _newItemId, int _count);
	/// @brief 選択中のアイテムを交換する
	/// @param _oldItemStack 交換する前の、もともとスロットにあったアイテム(参照型)
	/// @param _newItemId 交換したいアイテム
	/// @return 交換に成功したらtrue、失敗したらfalse
	bool SwapItem(ItemStack& _oldItemStack, ItemId _newItemId, int _count);
	/// @brief ホットバーにある全てのアイテムを取得する
	/// @return
	std::vector<ItemStack> GetAllSlotItem();
	/// @brief ホットバーにある全てのアイテムを削除する
	void ClearAllSlotItem();
	/// @brief 選択中のアイテムが切り替わった際に呼ばれるコールバックをセット
	/// @tparam T 呼び出し可能な型
	/// @param _func
	template <typename T> void SetOnChangedSelectedItemCallback(T&& _func);

  private:
	bool CanRemoveItem(ItemType _itemType, int _count = 0);
	void RemoveItem(ItemType _itemType, int _count = 0);
	bool SwapItemImpl(ItemStack& _oldItemStack, ItemId _newItemId, int _index, int _count = 1);
	/// @brief
	/// 指定された方向にフォーカスを移動。フォーカスは循環する。一番右のスロットでさらに右を押したら一番左へ行く。
	/// @param _dir フォーカスを移動する方向を指定する値
	void MoveFocusImpl(int _dir);
	SlotItemData& GetSlotItemData(int _idx);
	int GetSlotIndexFrom(ItemType _itemType);
	void OnChangedSelectedItem();
};

template <typename T>
inline void HotBar::SetOnChangedSelectedItemCallback(
    T&& _func)
{
	static_assert(std::is_invocable_v<T>);
	if constexpr (std::is_invocable_v<T>)
	{
		onChangeSelectedItem = std::forward<T>(_func);
	}
}
