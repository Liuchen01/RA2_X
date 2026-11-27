#pragma once

#include "CoreMinimal.h"
#include "MenuStore.h"
#include "SMenuPageBase.h"

class STextBlock;
class SVerticalBox;

/**
 * 页面 3：存档（SAVE / LOAD）。
 *
 * 顶部两个 tab 切「读取 / 保存」，下面 6 个槽位。
 * 数据真实读写 Saved/Saves/menu_saves.json，删除会真的把条目从文件里去掉。
 * 选中槽位后底部才出现操作按钮（读取 / 删除 / 写入）。
 */
class SSavesPage : public SMenuPageBase
{
public:
	SLATE_BEGIN_ARGS(SSavesPage)
		: _OwnerController()
		, _Toast()
	{
	}
		SLATE_ARGUMENT(TWeakObjectPtr<AMainMenuPlayerController>, OwnerController)
		SLATE_ARGUMENT(TSharedPtr<SMenuToast>, Toast)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

protected:
	virtual TSharedRef<SWidget> BuildBody() override;
	virtual TSharedRef<SWidget> BuildBottomBar() override;
	virtual TArray<FKeyHint> GetHints() const override;
	virtual FString GetStatusText() const override;

private:
	/** 读取 / 保存 两个 tab */
	TSharedRef<SWidget> BuildModeTabs();

	/** 单个槽位行。空槽位显示「空槽位 — 无存档数据」 */
	TSharedRef<SWidget> BuildSlotRow(const FSaveSlotData& Slot);

	/** 切 读取 / 保存 */
	void SetSaveMode(bool bSaveMode);

	/** 选中槽位 */
	void SetSelectedSlot(int32 SlotIndex);

	/** 从磁盘重载槽位并重建列表 */
	void ReloadSlots();

	/** 重建底部操作按钮（选中槽位或模式变化时） */
	void RefreshActionBar();

	/** 执行「读取」 */
	void ExecuteLoad();

	/** 执行「保存」：写一条演示存档到当前槽位 */
	void ExecuteSave();

	/** 执行「删除」：真的从文件移除 */
	void ExecuteDelete();

	/** 当前选中槽位是否可读 */
	bool CanLoadSelected() const;

	/** 当前选中槽位是否可删 */
	bool CanDeleteSelected() const;

	/** 槽位容器 */
	TSharedPtr<SVerticalBox> SlotListBox;

	/** 底部操作按钮区，选中变化时重建 */
	TSharedPtr<SHorizontalBox> ActionBar;

	/** 状态文本 */
	TSharedPtr<STextBlock> StatusText;

	/** 当前槽位数据 */
	TArray<FSaveSlotData> Slots;

	/** 当前选中槽位，INDEX_NONE 表示未选 */
	int32 SelectedSlot = INDEX_NONE;

	/** false = 读取模式，true = 保存模式 */
	bool bSaveMode = false;
};
