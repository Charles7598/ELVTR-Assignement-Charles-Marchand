#include "UIKitUserWidget.h"
#include "UIKitLibrary.h"
#include "UIKitStyle.h"

bool UUIKitUserWidget::Initialize()
{
	const bool bFirstInit = Super::Initialize();
	if (bFirstInit && !IsDesignTime() && WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return bFirstInit;
}

void UUIKitUserWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ApplyStyle();
}

void UUIKitUserWidget::SetStyle(UUIKitStyle* InStyle)
{
	Style = InStyle;
	ApplyStyle();
}

const UUIKitStyle& UUIKitUserWidget::GetStyle() const
{
	return UUIKitLibrary::GetStyleOrDefault(Style);
}
