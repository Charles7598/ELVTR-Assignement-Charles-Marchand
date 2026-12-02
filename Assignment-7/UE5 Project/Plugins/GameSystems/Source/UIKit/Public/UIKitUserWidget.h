#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "UIKitUserWidget.generated.h"

class UUIKitStyle;

/**
 * Base of the UI kit widgets.
 * - Style: every colour and font comes from a UUIKitStyle asset (the validated defaults when none is set).
 * - Layout: the WBP subclass may lay the widget out in the designer, naming its widgets as the C++ properties
 *   (BindWidgetOptional). When the WBP has no layout, the C++ builds the default layout of the spec, so a thin
 *   WBP that only sets class defaults and assets works out of the box.
 */
UCLASS(Abstract)
class UIKIT_API UUIKitUserWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Skin of this widget. Null = the UUIKitStyle class defaults. Parents pass theirs down with SetStyle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style")
	TObjectPtr<UUIKitStyle> Style;

	UFUNCTION(BlueprintCallable, Category = "Style")
	void SetStyle(UUIKitStyle* InStyle);

	/** The style in use (never null). */
	const UUIKitStyle& GetStyle() const;

	virtual bool Initialize() override;

protected:
	virtual void NativeConstruct() override;

	/** Builds the default layout into WidgetTree. Called once at runtime when the WBP has no layout of its own. */
	virtual void BuildDefaultLayout() {}

	/** Applies colours, brushes and fonts from the style. Called on construct and on SetStyle. */
	virtual void ApplyStyle() {}

	/** Creates a widget in this widget's tree. */
	template <typename TWidget>
	TWidget* MakeWidget(const TCHAR* Name, TSubclassOf<TWidget> Class = TWidget::StaticClass())
	{
		return WidgetTree ? WidgetTree->ConstructWidget<TWidget>(Class ? *Class : TWidget::StaticClass(), FName(Name)) : nullptr;
	}
};
