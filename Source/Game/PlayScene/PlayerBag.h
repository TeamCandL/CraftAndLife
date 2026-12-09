#pragma once
#include <Game/Game.h>
#include <Game/PlayScene/ItemSystem.h>
#include <limits>

/// @brief バッグ内のアイテムスタック
struct BagItemStack
{
	static constexpr ItemId EMPTY_STACK_ITEM_ID{
		std::numeric_limits<ItemId>::max()
	};  ///< バッグ内における、空のアイテム枠のID。バッグをソートする都合上、ItemId型の最大値に設定している。
	ItemId id{ EMPTY_STACK_ITEM_ID };
	int count{ 0 };

	int maxStack{ 64 };  ///< アイテムの最大スタック数

	/// @brief 空か否か
	/// @return 空ならtrue
	bool IsEmpty() const
	{
		return count <= 0 || id == EMPTY_STACK_ITEM_ID;
	}
	/// @brief 空のアイテムスタックを返す
	/// @return
	static BagItemStack EmptyStack()
	{
		return BagItemStack{};
	}
	/// @brief アイテムスタックをリセットする
	void Reset();
	bool operator==(const BagItemStack& _other) const = default;
};

/// @brief  クラフト時の、素材の充足状況(足りているか、いくら入っているか)をまとめた構造体
struct CraftMaterialRequirement
{
	ItemId id;          ///< アイテムのID
	bool isSufficient;  ///< 個数が足りているか
	int ownedCount;     ///< バッグに入っている個数
	int requiredCount;  ///< クラフトに必要な個数
};

/// @brief プレイヤーのバッグのデータ
struct PlayerBagData
{
	PlayerBagData();

  protected:
	std::vector<BagItemStack> items;  ///< バッグ内のアイテム
	int initialCapacity{ 20 };        ///< バッグの初期容量

	Resource<Audio> craftingSE{ "BGM_SE/Crafting.mp3" };  ///< クラフト成功SE
	Resource<Audio> mistakeSE{ "BGM_SE/Mistake.mp3" };    ///< クラフト失敗SE
};

/// @brief プレイヤーのバッグ
struct PlayerBag : ObjectBase<PlayerBagData>
{
	void Start() override;
	void Update() override;

	/// @brief バッグ内のアイテムを返す
	/// @return
	std::vector<BagItemStack> GetBagItems()
	{
		return items;
	}
	/// @brief バッグ内のアイテムを、ItemStack配列で返す
	/// @return
	std::vector<ItemStack> GetItemStacks();

	/// @brief バッグの容量を拡張
	/// @param _capacity 拡張する容量
	void ExpansionCapacity(const unsigned int _capacity);

	/// @brief アイテムがクラフト可能かどうか判定
	/// @param _id クラフトしたいアイテムのID
	/// @return クラフト可能ならtrue
	bool CanCraft(const ItemId _id);

	/// @brief アイテムが追加可能か判定
	/// @param _id
	/// @return
	bool CanAddItem(const ItemId _id);

	/// @brief IDを指定してクラフト
	/// @param _id
	bool TryCraft(const ItemId _id);

	/// @brief バッグにアイテムを追加する
	/// @param _id 追加するID
	/// @param _count 追加するアイテムの個数
	void AddItem(const ItemId _id);

	/// @brief 指定したアイテムのクラフトに必要な素材の充足状況の配列を返す
	/// @param _craftItemId
	/// @return ItemInfoの vector<CraftInfo> _craftInfoと同じ順番で格納された、素材の充足状況
	std::vector<CraftMaterialRequirement> GetCraftRequirements(const ItemId _craftItemId);
	/// @brief バッグ内のアイテムを全削除
	void ClearItems();
	/// @brief 指定したIdのアイテムを破棄する。破棄する個数は一つ
	/// @param _id
	/// @return 破棄に成功した場合true/失敗した場合false
	bool DiscardItem(const ItemId _id);
	/// @brief 指定したIdのアイテムの個数を返す。無いなら0
	/// @param _id
	/// @return
	int GetItemCount(const ItemId _id);

  private:
	void Sort();

	/// @brief
	/// クラフトに必要な条件を満たしているアイテムのスロットを検索して、見つかればそのインデックスを返す。見つからなければ-1を返す
	/// @param _craftInfo クラフトに必要なアイテムの情報
	/// @return スロットへのインデックス。見つからなければ-1
	int FindCraftMaterialSlot(const CraftInfo& _craftInfo) const;
};
