//////////////////////////////////////////////////////////////////////
// UIElement.cpp
#include "stdafx.h"
#include "UIElement.h"
#include "UIRender.h"
#include "FontRenderer.h"
#include "CharacterInfo.h"
#include "Language.h"
#include <cwctype>

// dump 10D99390 (the dump leaves m_Style uninitialized; it is zeroed here)
UIElement::UIElement(float fX, float fY, float fWidth, float fHeight, float fScale, int iType)
{
	this->m_fX = 0.0f;
	this->m_fY = 0.0f;
	this->m_fWidth = fWidth;
	this->m_fHeight = fHeight;
	this->m_fScale = fScale;
	this->m_fOffsetX = fX;
	this->m_fOffsetY = fY;
	this->m_iState = UI_STATE_NORMAL;

	memset(this->m_Style, 0, sizeof(this->m_Style));

	this->m_iType = iType;
	this->m_bVisible = true;
	this->m_bOpen = false;
	this->m_bStateStyle = true;
}

// dump 10D994D0
void UIElement::SetPosition(float fX, float fY)
{
	this->m_fX = fX + this->m_fScale * this->m_fOffsetX;
	this->m_fY = fY + this->m_fScale * this->m_fOffsetY;
}

// dump 10D99500
void UIElement::SetSize(float fWidth, float fHeight)
{
	this->m_fWidth = fWidth;
	this->m_fHeight = fHeight;
}

// dump 10D588C0
void UIElement::OnClick()
{
}

// dump 10D99440
bool UIElement::IsMouseOver(int iX, int iY)
{
	float fX = (float)iX;
	float fY = (float)iY;

	return fX >= this->m_fX && this->m_fX + this->m_fScale * this->m_fWidth >= fX && fY >= this->m_fY && this->m_fY + this->m_fScale * this->m_fHeight >= fY;
}

// dump 10D99590
bool UIElement::IsMouseIn()
{
	return this->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);
}

// dump 10D99530
bool UIElement::Click(int iX, int iY, bool bClick, float fParentX, float fParentY)
{
	if (this->IsMouseOver(iX, iY) == false || bClick == false)
	{
		return false;
	}

	this->OnClick();
	return true;
}

// dump 10D99520
void UIElement::SetState(int iState)
{
	if (iState != this->m_iState)
	{
		this->m_iState = iState;
	}
}

// dump 10D994A0
void UIElement::SetHoverState(int iX, int iY)
{
	this->SetState((this->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY) != false) ? UI_STATE_HOVER : UI_STATE_NORMAL);
}

// dump 10D99410
void UIElement::SetStyle(int iIndex, const UI_ELEMENT_STYLE* lpStyle)
{
	this->m_Style[iIndex] = *lpStyle;
}

// Source-only embedded-label initialization; the real label constructor owns its clock query.
UILabel::UILabel() : UIElement(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, UI_ELEMENT_LABEL)
{
	this->m_fColor[0] = UI_LABEL_COLOR;
	this->m_fColor[1] = UI_LABEL_COLOR;
	this->m_fColor[2] = UI_LABEL_COLOR;
	this->m_fScroll = 0.0f;
	this->m_fImageU = 0.0f;
	this->m_fImageV = 0.0f;
	this->m_fImageUWidth = 0.0f;
	this->m_fImageVHeight = 0.0f;
	this->m_fImageWidth = 0.0f;
	this->m_fImageHeight = 0.0f;
	this->m_iImage = 0;
	this->m_LastTime = std::chrono::steady_clock::time_point();
	this->m_iAlign = FONT_ALIGN_LEFT;
}

// dump 10DA27C0
UILabel::UILabel(float fX, float fY, float fWidth, float fHeight, float fScale, const std::string& strText, int iAlign) : UIElement(fX, fY, fWidth, fHeight, fScale, UI_ELEMENT_LABEL)
{
	this->m_fColor[0] = UI_LABEL_COLOR;
	this->m_fColor[1] = UI_LABEL_COLOR;
	this->m_fColor[2] = UI_LABEL_COLOR;
	this->m_strText = strText;
	this->m_fScroll = 0.0f;
	this->m_fImageU = 0.0f;
	this->m_fImageV = 0.0f;
	this->m_fImageUWidth = 0.0f;
	this->m_fImageVHeight = 0.0f;
	this->m_fImageWidth = 0.0f;
	this->m_fImageHeight = 0.0f;
	this->m_iImage = 0;
	this->m_LastTime = std::chrono::steady_clock::now();
	this->m_iAlign = iAlign;
}

// dump 10DA2970: the text box is the label in window pixels, y at its bottom (CFontRenderer flips it); a text that does not
// fit scrolls while the mouse is on the label (the dump also calls ToScreenX(m_fX) / ToScreenY(m_fY) and drops the results)
void UILabel::Render()
{
	if (this->m_iImage > 0)
	{
		CUIRender::RenderImage(this->m_iImage, this->m_fX, this->m_fY, this->m_fImageWidth, this->m_fImageHeight, this->m_fImageU, this->m_fImageV, this->m_fImageUWidth, this->m_fImageVHeight, this->m_fScale);
	}

	float fWidth = CUIRender::ToScreenX(this->m_fWidth) * this->m_fScale;
	float fHeight = CUIRender::ToScreenY(this->m_fHeight) * this->m_fScale;
	float fBottom = this->m_fScale * this->m_fHeight + this->m_fY;

	std::chrono::steady_clock::time_point Now = std::chrono::steady_clock::now();

	float fDelta = (float)(double)(Now - this->m_LastTime).count() / UI_NANOSECONDS;

	this->m_LastTime = Now;

	if (this->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY) != false)
	{
		gFontRenderer.RenderTextScroll(this->m_strText, this->m_fX, fBottom, fWidth, fHeight, 1.0f, this->m_fColor[0], this->m_fColor[1], this->m_fColor[2], 1.0f, this->m_iAlign, min(UI_LABEL_SCROLL_MAX_STEP, fDelta), &this->m_fScroll, false, false);
	}
	else
	{
		this->m_fScroll = 0.0f;

		gFontRenderer.RenderText(this->m_strText, this->m_fX, fBottom, fWidth, fHeight, 1.0f, this->m_fColor[0], this->m_fColor[1], this->m_fColor[2], 1.0f, this->m_iAlign, false);
	}
}

// dump 10D588C0
void UILabel::Update()
{
}

// dump 10DA2BA0
void UILabel::SetText(const std::string& strText)
{
	if (&this->m_strText != &strText)
	{
		this->m_strText.assign(strText);
	}
}

// dump 10D8F410: the label of the text is built by UpdateLabel (the dump initializes it inline first)
UIButton::UIButton(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fScale, const std::string& strText) : UIElement(fX, fY, fWidth, fHeight, fScale, UI_ELEMENT_BUTTON), m_Label()
{
	this->m_iBitmap = iBitmap;
	this->m_strText = strText;
	this->m_fTextScale = fScale;

	this->UpdateLabel();
}

// dump 10D8F660: a centered label of the button box (called by the constructor, with the button at 0 / 0)
void UIButton::UpdateLabel()
{
	this->m_Label = UILabel(this->m_fX, this->m_fY, this->m_fWidth, this->m_fHeight, this->m_fTextScale, this->m_strText, FONT_ALIGN_CENTER);
}

// dump 10D8F8D0
void UIButton::Render()
{
	this->RenderBackground();

	this->m_Label.SetPosition(this->m_fX, this->m_fY);
	this->m_Label.Render();
}

// dump 10D588C0
void UIButton::Update()
{
}

// dump 10D8F8B0 (std::bad_function_call without a callback, as the dump)
void UIButton::OnClick()
{
	this->m_Callback();
}

// dump 10D8F910
void UIButton::SetCallback(std::function<void()> Callback)
{
	this->m_Callback = Callback;
}

// dump 10D8F980: style of the state, or style 1 when the style does not follow the state
void UIButton::RenderBackground()
{
	UI_ELEMENT_STYLE* lpStyle = (this->m_bStateStyle != false) ? &this->m_Style[this->m_iState] : &this->m_Style[UI_STATE_DISABLED];

	CUIRender::RenderImage(this->m_iBitmap, this->m_fX, this->m_fY, this->m_fScale * this->m_fWidth, this->m_fScale * this->m_fHeight, lpStyle->fU, lpStyle->fV, lpStyle->fUWidth, lpStyle->fVHeight, 1.0f);
}

// dump 10D99770: the label is built by UpdateLabel (the dump initializes it inline first, like UIButton)
UIInputField::UIInputField(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fScale, const std::string& strText) : UIElement(fX, fY, fWidth, fHeight, fScale, UI_ELEMENT_INPUT_FIELD), m_Label()
{
	this->m_iBackgroundBitmap = 0;
	this->m_strText = strText;
	this->m_strInitText = strText;
	this->m_fTextScale = fScale;

	memset(&this->m_Background, 0, sizeof(this->m_Background));

	this->m_bFocus = false;
	this->m_bCaret = false;
	this->m_ullCaretTime = GetTickCount64();
	this->m_iCursor = 0;
	this->m_iMaxLength = 0;
	this->m_bNumber = false;
	this->m_iMaxValue = 0;

	this->UpdateLabel();
}

// dump 10D99970: a centered label of the field box
void UIInputField::UpdateLabel()
{
	this->m_Label = UILabel(this->m_fX, this->m_fY, this->m_fWidth, this->m_fHeight, this->m_fTextScale, this->m_strText, FONT_ALIGN_CENTER);
}

// dump 10D99B50: the background (never set), the text; with the focus and the caret on, the dump measures the text
// (CFontRenderer 10DB6260) and drops the width: no caret is drawn
void UIInputField::Render()
{
	if (this->m_iBackgroundBitmap != 0)
	{
		this->RenderBackground();
	}

	this->m_Label.SetPosition(this->m_fX, this->m_fY);
	this->m_Label.Render();

	if (this->m_bFocus != false && this->m_bCaret != false)
	{
		gFontRenderer.MeasureText(std::string(this->m_Label.m_strText), false, 0.0f);
	}
}

// dump 10D9A020
void UIInputField::RenderBackground()
{
	CUIRender::RenderImage(this->m_iBackgroundBitmap, this->m_fX, this->m_fY, this->m_Background.fWidth, this->m_Background.fHeight, this->m_Background.fU, this->m_Background.fV, this->m_Background.fUWidth, this->m_Background.fVHeight, this->m_fTextScale);
}

// dump 10D99C30
void UIInputField::Update()
{
	if (this->m_bFocus == false)
	{
		this->m_bCaret = false;
		return;
	}

	ULONGLONG ullTime = GetTickCount64();

	if (ullTime - this->m_ullCaretTime >= UI_INPUT_CARET_TIME)
	{
		this->m_ullCaretTime = ullTime;
		this->m_bCaret = this->m_bCaret == false;
	}
}

// dump 10D8F8B0 (std::bad_function_call without a callback, as the dump)
void UIInputField::OnClick()
{
	this->m_Callback();
}

// dump 10D99CA0: keys of the focused field; Enter calls the callback, the numbers are clamped to m_iMaxValue ("0" when
// they cannot be read)
bool UIInputField::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_bFocus == false)
	{
		return false;
	}

	if (uMsg == WM_KEYDOWN)
	{
		switch (wParam)
		{
			case VK_ESCAPE:
				this->m_bFocus = false;
				break;

			case VK_LEFT:
				if (this->m_iCursor > 0)
				{
					this->m_iCursor--;
				}
				break;

			case VK_RIGHT:
				if ((DWORD)this->m_iCursor < this->m_strText.size())
				{
					this->m_iCursor++;
				}
				break;
		}

		return true;
	}

	if (uMsg != WM_CHAR)
	{
		return false;
	}

	int iChar = LOWORD(wParam);

	if (iChar == VK_BACK)
	{
		if (this->m_iCursor > 0 && this->m_strText.size() != 0)
		{
			this->m_strText.erase(this->m_iCursor - 1, 1);
			this->m_iCursor--;
		}
	}
	else if (iChar == VK_RETURN)
	{
		if (this->m_Callback)
		{
			this->m_Callback();
		}

		this->m_bFocus = false;
	}
	else
	{
		if (this->m_bNumber != false && (std::iswdigit(static_cast<wint_t>(iChar)) == 0))
		{
			return true;
		}

		if (this->m_strText.size() < (DWORD)this->m_iMaxLength)
		{
			this->m_strText.insert(this->m_iCursor, 1, (char)iChar);
			this->m_iCursor++;
		}

		if (this->m_bNumber != false && this->m_strText.size() != 0)
		{
			try
			{
				long long llValue = std::stoll(this->m_strText, NULL, 10);

				if (llValue > (long long)this->m_iMaxValue)
				{
					llValue = (long long)this->m_iMaxValue;
				}

				this->m_strText = std::to_string(llValue);
			}
			catch (...)
			{
				this->m_strText.assign("0", 1);	// dump 10D99EF0 / 10E8E058
			}

			this->m_iCursor = (int)this->m_strText.size();
		}
	}

	this->m_Label.SetText(this->m_strText);
	return true;
}

// dump 10D99FD0
bool UIInputField::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (uMsg != WM_LBUTTONDOWN)
	{
		return false;
	}

	if (this->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY) != false)
	{
		this->m_iCursor = (int)this->m_strText.size();
		this->m_bFocus = true;
		return true;
	}

	this->m_bFocus = false;
	return false;
}

// dump 10DA2C50 (the dump leaves m_Background uninitialized; it is zeroed here)
UILayoutGroup::UILayoutGroup(float fX, float fY, float fWidth, float fHeight, float fScale, int iOrientation, int iAlign) : UIElement(fX, fY, fWidth, fHeight, fScale, UI_ELEMENT_LAYOUT_GROUP)
{
	this->m_iOrientation = iOrientation;
	this->m_iAlign = iAlign;
	this->m_fSpacing = 0.0f;
	this->m_fPaddingLeft = 0.0f;
	this->m_fPaddingRight = 0.0f;
	this->m_fPaddingTop = 0.0f;
	this->m_fPaddingBottom = 0.0f;

	memset(&this->m_Background, 0, sizeof(this->m_Background));

	this->m_bBackground = false;
	this->m_iBackgroundBitmap = 0;
	this->m_iScroll = 0;
}

// dump 10DA3360: vertical groups draw the children from m_iScroll while their heights fit in the group (the dump also
// calls ToScreenX / ToScreenY on the box and drops the results)
void UILayoutGroup::Render()
{
	if (this->m_bVisible == false)
	{
		return;
	}

	if (this->m_bBackground != false)
	{
		CUIRender::RenderImage(this->m_iBackgroundBitmap, this->m_fX, this->m_fY, this->m_fScale * this->m_fWidth, this->m_fScale * this->m_fHeight, this->m_Background.fU, this->m_Background.fV, this->m_Background.fUWidth, this->m_Background.fVHeight, 1.0f);
	}

	float fHeight = 0.0f;
	int iIndex = 0;

	const size_t iChildCount = this->m_Children.size();

	for (size_t n = 0; n < iChildCount && n < this->m_Children.size(); n++)
	{
		UIElement* Child = this->m_Children[n].get();
		if (this->m_iOrientation == 0)
		{
			float fNext = fHeight + Child->m_fHeight;

			if (this->m_fHeight >= fNext && iIndex >= this->m_iScroll)
			{
				fHeight = fNext;

				Child->Render();
			}

			iIndex++;
		}
		else
		{
			Child->Render();
		}
	}
}

// dump 10DA3570
void UILayoutGroup::Update()
{
	const size_t iChildCount = this->m_Children.size();

	for (size_t n = 0; n < iChildCount && n < this->m_Children.size(); n++)
	{
		UIElement* Child = this->m_Children[n].get();
		Child->Update();
	}
}

// dump 10DA2D30
void UILayoutGroup::AddChild(std::shared_ptr<UIElement> Child)
{
	this->m_Children.push_back(Child);
}

// dump 10DA3040: positions of the children from the absolute position of the group (child groups are laid out too)
void UILayoutGroup::Layout()
{
	float fInnerWidth = (this->m_fWidth - this->m_fPaddingLeft - this->m_fPaddingRight) * this->m_fScale;
	float fSpacing = this->m_fSpacing * this->m_fScale;
	float fLeft = this->m_fPaddingLeft * this->m_fScale;
	float fX = fLeft + this->m_fX;
	float fY = this->m_fPaddingTop * this->m_fScale + this->m_fY;

	const size_t iChildCount = this->m_Children.size();

	for (size_t n = 0; n < iChildCount && n < this->m_Children.size(); n++)
	{
		UIElement* Child = this->m_Children[n].get();
		UIElement* lpChild = Child;

		float fChildWidth = this->m_fScale * lpChild->m_fWidth;
		float fChildHeight = this->m_fScale * lpChild->m_fHeight;

		if (this->m_iOrientation == 0)
		{
			float fChildX = (this->m_iAlign == 1) ? ((fInnerWidth - fChildWidth) * 0.5f + (fLeft + this->m_fX)) : fX;

			lpChild->SetPosition(fChildX, fY);

			fY += fChildHeight + fSpacing;
		}
		else if (this->m_iOrientation == 1)
		{
			lpChild->SetPosition(fX, fY);

			fX += fChildWidth + fSpacing;
		}
		else if (this->m_iOrientation == 2)
		{
			float fRowX = fLeft + this->m_fX;

			if (fChildWidth + fX > fRowX + fInnerWidth)
			{
				fX = fRowX;
				fY += fChildHeight + fSpacing;
			}

			lpChild->SetPosition(fX, fY);

			fX += fChildWidth + fSpacing;
		}

		if (n >= this->m_Children.size())
		{
			break;
		}

		UIElement* Current = this->m_Children[n].get();
		if (Current->m_iType == UI_ELEMENT_LAYOUT_GROUP)
		{
			std::shared_ptr<UILayoutGroup> Group = std::dynamic_pointer_cast<UILayoutGroup>(this->m_Children[n]);	// dump 10DA2BD0

			if (Group != NULL)
			{
				Group->Layout();
			}
		}
	}
}

// dump 10DA2DE0: layout of the children iFirst..iLast - 1 (m_iScroll = iFirst); vertical groups only place the children
// whose heights still fit in the group
void UILayoutGroup::LayoutRange(int iFirst, int iLast)
{
	int iCount = (int)this->m_Children.size();

	if ((DWORD)iFirst >= (DWORD)iCount)
	{
		return;
	}

	this->m_iScroll = iFirst;

	if ((DWORD)iLast > (DWORD)iCount)
	{
		iLast = iCount;
	}

	float fHeight = 0.0f;
	float fInnerWidth = (this->m_fWidth - this->m_fPaddingLeft - this->m_fPaddingRight) * this->m_fScale;
	float fLeft = this->m_fScale * this->m_fPaddingLeft;
	float fSpacing = this->m_fScale * this->m_fSpacing;
	float fX = fLeft + this->m_fX;
	float fY = this->m_fScale * this->m_fPaddingTop + this->m_fY;

	for (int n = iFirst; (DWORD)n < (DWORD)iLast && static_cast<size_t>(n) < this->m_Children.size(); n++)
	{
		UIElement* Child = this->m_Children[n].get();
		UIElement* lpChild = Child;

		float fChildWidth = this->m_fScale * lpChild->m_fWidth;
		float fChildHeight = lpChild->m_fHeight * this->m_fScale;

		if (this->m_iOrientation == 0)
		{
			if (this->m_fHeight > lpChild->m_fHeight + fHeight)
			{
				float fChildX = (this->m_iAlign == 1) ? ((fInnerWidth - fChildWidth) * 0.5f + (fLeft + this->m_fX)) : fX;

				lpChild->SetPosition(fChildX, fY);

				if (static_cast<size_t>(n) >= this->m_Children.size())
				{
					break;
				}

				lpChild = this->m_Children[n].get();
				fHeight += lpChild->m_fHeight;
				fY += fChildHeight + fSpacing;
			}
		}
		else
		{
			lpChild->SetPosition(fX, fY);

			fX += fChildWidth + fSpacing;
		}

		if (static_cast<size_t>(n) >= this->m_Children.size())
		{
			break;
		}

		UIElement* Current = this->m_Children[n].get();
		if (Current->m_iType == UI_ELEMENT_LAYOUT_GROUP)
		{
			std::shared_ptr<UILayoutGroup> Group = std::dynamic_pointer_cast<UILayoutGroup>(this->m_Children[n]);	// dump 10DA2BD0

			if (Group != NULL)
			{
				Group->LayoutRange(Group->m_iScroll, (int)Group->m_Children.size());
			}
		}
	}
}

// dump 10DA3490
void UILayoutGroup::SetBackground(UI_ELEMENT_STYLE Style, int iBitmap)
{
	this->m_bBackground = true;
	this->m_Background = Style;
	this->m_iBackgroundBitmap = iBitmap;
}

// dump 10DA34C0
void UILayoutGroup::SetPadding(float fLeft, float fRight, float fTop, float fBottom)
{
	this->m_fPaddingLeft = fLeft;
	this->m_fPaddingRight = fRight;
	this->m_fPaddingTop = fTop;
	this->m_fPaddingBottom = fBottom;
}

// dump 10DA3550
void UILayoutGroup::SetSpacing(float fSpacing)
{
	this->m_fSpacing = fSpacing;
}

// dump 10DA3500
void UILayoutGroup::Scroll(int iCount)
{
	DWORD dwScroll = static_cast<DWORD>(iCount) + static_cast<DWORD>(this->m_iScroll);
	int iScroll;
	memcpy(&iScroll, &dwScroll, sizeof(iScroll));
	int iMax = (int)this->m_Children.size() - this->GetVisibleCount();

	iMax = (iMax > 0) ? iMax : 0;
	iScroll = (iScroll >= 0) ? iScroll : 0;

	this->m_iScroll = (iScroll > iMax) ? iMax : iScroll;
}

// dump 10DA32A0: children of the height of the first one that fit in the group (at least 1; no check of an empty group)
int UILayoutGroup::GetVisibleCount()
{
	if (this->m_Children.empty())
	{
		return 0;
	}

	float fRowHeight = this->m_Children[0]->m_fHeight;

	float fCount = this->m_fHeight / fRowHeight;

	if (CUIRender::CanTruncateToInt(fCount) == false)
	{
		return 1;
	}

	int iCount = (int)fCount;

	return (iCount < 1) ? 1 : iCount;
}

// dump 10DA32D0: removes the children, all of them or all but the first one (m_iScroll is kept)
void UILayoutGroup::Clear(bool bKeepFirst)
{
	if (bKeepFirst != false)
	{
		if (this->m_Children.empty() == false)
		{
			this->m_Children.erase(this->m_Children.begin() + 1, this->m_Children.end());
		}

		return;
	}

	this->m_Children.clear();
}

// dump 10DA5DF0: the label is built by InitLayout (the dump initializes it inline first, like UIButton)
UIMsgBox::UIMsgBox(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fScale, int iType, const std::string& strText) : UIElement(fX, fY, fWidth, fHeight, fScale, UI_ELEMENT_MSGBOX), m_Label()
{
	this->m_iBitmap = iBitmap;
	this->m_strText = strText;
	this->m_fTextScale = fScale;

	memset(&this->m_Separator, 0, sizeof(this->m_Separator));

	this->m_iType = iType;

	this->InitLayout();
}

// dump 10DA6030: two frame pieces (size of the box), centered (y halved, as the dump), the buttons of the type and the
// separator under the title
void UIMsgBox::InitLayout()
{
	static const UI_ELEMENT_STYLE Frame[2] =	// dump 10E8E6B0 / 10E8E6D0 / 10E8E6C0
	{
		{ 339.0f, 0.0f, 298.0f, 50.0f, 298.0f, 50.0f },
		{ 13.0f, 305.0f, 298.0f, 66.0f, 298.0f, 66.0f },
	};

	this->m_fWidth = 0.0f;
	this->m_fHeight = 0.0f;

	this->m_Frame.assign(Frame, Frame + 2);

	this->m_Label = UILabel(this->m_fX, this->m_fY + UI_MSGBOX_TITLE_Y, UI_MSGBOX_TITLE_WIDTH, UI_MSGBOX_TITLE_HEIGHT, this->m_fTextScale, this->m_strText, FONT_ALIGN_CENTER);

	float fWidth = 0.0f;

	for (std::vector<UI_ELEMENT_STYLE>::iterator it = this->m_Frame.begin(); it != this->m_Frame.end(); it++)
	{
		fWidth = max(it->fWidth, fWidth);

		this->m_fHeight += it->fHeight;
	}

	this->m_fWidth = fWidth;

	float fPos[2];

	CUIRender::CenterPosition(fPos, this->m_fWidth, this->m_fHeight, this->m_fTextScale);

	this->m_fX = fPos[0];
	this->m_fY = fPos[1] * 0.5f;

	this->CreateButtons();

	UI_ELEMENT_STYLE Separator = { 7.0f, 56.0f, 280.0f, 5.0f, 299.0f, 5.0f };	// dump 10DA6393

	this->m_Separator = Separator;
}

// local part of 10DA63F0: one button of the box (iButton 0 = Ok / Yes, 1 = Cancel / No)
void UIMsgBox::AddButton(int iText, float fX, float fY, int iButton)
{
	static const UI_ELEMENT_STYLE Style[UI_ELEMENT_STYLE_COUNT] =	// dump 10E8E680 / 10E8E660 / 10E8E6A0 / 10E8E690 / 10E8E670
	{
		{ 78.0f, 1.0f, 72.0f, 33.0f, 123.0f, 33.0f },
		{ 2.0f, 1.0f, 72.0f, 33.0f, 72.0f, 33.0f },
		{ 155.0f, 1.0f, 72.0f, 33.0f, 72.0f, 33.0f },
		{ 233.0f, 1.0f, 72.0f, 33.0f, 72.0f, 33.0f },
	};

	std::string strText = CLanguage::GetMainTextUtf8(iText);

	std::shared_ptr<UIButton> Button = std::make_shared<UIButton>(this->m_iBitmap, fX, fY, UI_MSGBOX_BUTTON_WIDTH, UI_MSGBOX_BUTTON_HEIGHT, this->m_fTextScale, strText);	// dump 10D8ABB0

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		Button->SetStyle(n, &Style[n]);
	}

	if (iButton == 0)
	{
		Button->SetCallback([this]() { this->OnOk(); });		// dump 10DA6F00
	}
	else
	{
		Button->SetCallback([this]() { this->OnCancel(); });	// dump 10DA6F10
	}

	this->m_Buttons.push_back(Button);
}

// dump 10DA63F0: buttons of the type, relative to the box
void UIMsgBox::CreateButtons()
{
	this->m_Buttons.clear();

	float fY = this->m_fHeight * 0.5f + UI_MSGBOX_BUTTON_Y;

	switch (this->m_iType)
	{
		case UI_MSGBOX_OK:
			this->AddButton(MAIN_TEXT_OK, this->m_fWidth * 0.5f - UI_MSGBOX_BUTTON_X, fY, 0);
			break;

		case UI_MSGBOX_YES_NO:
			this->AddButton(MAIN_TEXT_YES, this->m_fWidth / 3.0f - UI_MSGBOX_BUTTON_X, fY, 0);
			this->AddButton(MAIN_TEXT_NO, this->m_fWidth * 0.5f, fY, 1);
			break;

		case UI_MSGBOX_OK_CANCEL:
			this->AddButton(MAIN_TEXT_OK, this->m_fWidth / 3.0f - UI_MSGBOX_BUTTON_X, fY, 0);
			this->AddButton(MAIN_TEXT_CANCEL, this->m_fWidth * 0.5f, fY, 1);
			break;
	}
}

// dump 10DA2340
void UIMsgBox::SetText(const std::string& strText)
{
	if (&this->m_strText != &strText)
	{
		this->m_strText.assign(strText);
	}

	this->m_Label.SetText(strText);
}

// dump 10DA6D10
void UIMsgBox::SetCallback(std::function<void(bool)> Callback)
{
	this->m_Callback = Callback;
}

// dump 10DA6C90
void UIMsgBox::OnOk()
{
	if (this->m_Callback)
	{
		this->m_Callback(true);
	}

	this->m_bOpen = false;
}

// dump 10DA6000
void UIMsgBox::OnCancel()
{
	if (this->m_Callback)
	{
		this->m_Callback(false);
	}

	this->m_bOpen = false;
}

// dump 10DA6CC0
void UIMsgBox::Render()
{
	if (this->m_bOpen == false)
	{
		return;
	}

	this->RenderFrame();

	this->m_Label.SetPosition(this->m_fX, this->m_fY);
	this->m_Label.Render();
}

// dump 10D588C0
void UIMsgBox::Update()
{
}

// dump 10DA6F70
void UIMsgBox::RenderFrame()
{
	float fY = this->m_fY;

	const size_t iFrameCount = this->m_Frame.size();

	for (size_t n = 0; n < iFrameCount && n < this->m_Frame.size(); n++)
	{
		const UI_ELEMENT_STYLE Frame = this->m_Frame[n];
		const float fStep = Frame.fHeight * this->m_fTextScale;
		CUIRender::RenderImage(UI_FRAME_BITMAP, this->m_fX, fY, Frame.fWidth, Frame.fHeight, Frame.fU, Frame.fV, Frame.fUWidth, Frame.fVHeight, this->m_fTextScale);

		fY += fStep;
	}

	float fSeparatorY = this->m_fTextScale * this->m_Frame[0].fHeight + this->m_fY - UI_MSGBOX_SEPARATOR_Y;

	CUIRender::RenderImage(this->m_iBitmap, this->m_fX, fSeparatorY, this->m_Separator.fWidth, this->m_Separator.fHeight, this->m_Separator.fU, this->m_Separator.fV, this->m_Separator.fUWidth, this->m_Separator.fVHeight, this->m_fTextScale);

	this->RenderButtons();
}

// dump 10DA70D0 (no check of the cast, as the dump)
void UIMsgBox::RenderButtons()
{
	const size_t iButtonCount = this->m_Buttons.size();

	for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
	{
		glPushAttrib(GL_ALL_ATTRIB_BITS);	// 0xFFFFF

		UIButton* lpButton = dynamic_cast<UIButton*>(this->m_Buttons[n].get());

		lpButton->SetPosition(this->m_fX, this->m_fY);
		lpButton->Render();

		glPopAttrib();
	}
}

// dump 10DA6D80
bool UIMsgBox::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_bOpen == false)
	{
		return false;
	}

	if (uMsg == WM_LBUTTONDOWN)
	{
		const size_t iButtonCount = this->m_Buttons.size();

		for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
		{
			if (this->m_Buttons[n]->Click(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY, true, this->m_fX, this->m_fY) != false)
			{
				if (n < this->m_Buttons.size())
				{
					this->m_Buttons[n]->SetState(UI_STATE_PRESSED);
				}
				return true;
			}

			if (n >= this->m_Buttons.size())
			{
				break;
			}

			this->m_Buttons[n]->SetState(UI_STATE_NORMAL);
		}
	}
	else if (uMsg == WM_MOUSEMOVE)
	{
		const size_t iButtonCount = this->m_Buttons.size();

		for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
		{
			this->m_Buttons[n]->SetHoverState(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);
		}
	}

	return false;
}

// dump 10D98170
UIDropDown::UIDropDown(float fX, float fY, float fWidth, float fHeight, float fScale) : UIElement(fX, fY, fWidth, fHeight, fScale, UI_ELEMENT_DROPDOWN)
{
	static const UI_ELEMENT_STYLE ButtonStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10D9829B..10D98345
	{
		{ 65.0f, 3.0f, 25.0f, 25.0f, 25.0f, 25.0f },
		{ 95.0f, 3.0f, 25.0f, 25.0f, 25.0f, 25.0f },
		{ 4.0f, 3.0f, 25.0f, 25.0f, 25.0f, 25.0f },
		{ 35.0f, 3.0f, 25.0f, 25.0f, 25.0f, 25.0f },
	};

	static const UI_ELEMENT_STYLE ListStyle[4] =	// dump 10D9838B..10D98476: top, item, bottom, hover
	{
		{ 1.0f, 32.0f, 180.0f, 34.0f, 180.0f, 34.0f },
		{ 1.0f, 71.0f, 180.0f, 32.0f, 180.0f, 32.0f },
		{ 1.0f, 109.0f, 180.0f, 33.0f, 180.0f, 33.0f },
		{ 4.0f, 148.0f, 175.0f, 31.0f, 175.0f, 31.0f },
	};

	this->m_iSelected = -1;
	this->m_iValue = -1;
	this->m_bOpen = false;

	memcpy(this->m_ButtonStyle, ButtonStyle, sizeof(this->m_ButtonStyle));

	this->m_TopStyle = ListStyle[0];
	this->m_ItemStyle = ListStyle[1];
	this->m_BottomStyle = ListStyle[2];
	this->m_HoverStyle = ListStyle[3];

	this->m_List = std::make_shared<UILayoutGroup>(0.0f, 0.0f, fWidth, fHeight, fScale, 0, 1);

	this->m_List->SetSize(fWidth, this->m_ItemStyle.fHeight * UI_DROPDOWN_LIST_ROWS);
	this->m_List->SetSpacing(0.0f);
	this->m_List->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);

	this->m_bOpen = false;

	this->m_Button = std::make_shared<UIButton>(UI_DROPDOWN_BITMAP, 0.0f, 0.0f, this->m_ButtonStyle[2].fWidth, this->m_ButtonStyle[2].fHeight, fScale, "");
	this->m_Label = std::make_shared<UILabel>(0.0f, 0.0f, UI_DROPDOWN_LABEL_WIDTH, this->m_ButtonStyle[2].fHeight, fScale, "", FONT_ALIGN_LEFT);

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		this->m_Button->SetStyle(n, &this->m_ButtonStyle[2]);
	}

	this->m_Button->SetCallback([this]() { this->m_bOpen = this->m_bOpen == false; });	// dump 10D99360

	this->m_Row = std::make_shared<UILayoutGroup>(0.0f, 0.0f, UI_DROPDOWN_ROW_WIDTH, fHeight, fScale, 1, 1);

	this->m_Row->AddChild(this->m_Button);
	this->m_Row->AddChild(this->m_Label);
}

// dump 10D98DA0: the open list draws its top piece, a middle piece from the third item on and a bottom piece when it has two
// items or more (the dump also casts every child of the list to UILabel and drops the result)
void UIDropDown::Render()
{
	float fX = this->m_fX + UI_DROPDOWN_LIST_OFFSET;
	float fY = this->m_fY + UI_DROPDOWN_LIST_OFFSET;

	this->m_List->SetPosition(fX, fY);

	if (this->m_bOpen != false)
	{
		CUIRender::RenderImage(UI_DROPDOWN_BITMAP, fX, fY, this->m_TopStyle.fWidth, this->m_TopStyle.fHeight, this->m_TopStyle.fU, this->m_TopStyle.fV, this->m_TopStyle.fUWidth, this->m_TopStyle.fVHeight, this->m_fScale);

		float fOffset = this->m_fScale * this->m_TopStyle.fHeight;

		for (size_t n = 0; n < this->m_Items.size(); n++)
		{
			if (n >= 2)
			{
				CUIRender::RenderImage(UI_DROPDOWN_BITMAP, fX, fY + fOffset, this->m_ItemStyle.fWidth, this->m_ItemStyle.fHeight, this->m_ItemStyle.fU, this->m_ItemStyle.fV, this->m_ItemStyle.fUWidth, this->m_ItemStyle.fVHeight, this->m_fScale);

				fOffset += this->m_fScale * this->m_ItemStyle.fHeight;
			}
		}

		if (this->m_Items.size() >= 2)
		{
			CUIRender::RenderImage(UI_DROPDOWN_BITMAP, fX, fY + fOffset, this->m_BottomStyle.fWidth, this->m_BottomStyle.fHeight, this->m_BottomStyle.fU, this->m_BottomStyle.fV, this->m_BottomStyle.fUWidth, this->m_BottomStyle.fVHeight, this->m_fScale);
		}

		this->m_List->Layout();
		this->m_List->Render();
	}

	if (this->m_Row != NULL)
	{
		this->m_Row->SetPosition(this->m_fX, this->m_fY);
		this->m_Row->Layout();
		this->m_Row->Render();
	}
}

// dump 10D588C0
void UIDropDown::Update()
{
}

// dump 10D98A50: a centered label of the item size; the list grows to one item more than it has
void UIDropDown::AddItem(int iValue, const std::string& strText)
{
	UI_DROPDOWN_ITEM Item;

	Item.iValue = iValue;
	Item.Label = std::make_shared<UILabel>(0.0f, 0.0f, this->m_ItemStyle.fWidth, this->m_ItemStyle.fHeight, this->m_fScale, strText, FONT_ALIGN_CENTER);

	this->m_Items.push_back(Item);
	this->m_List->AddChild(Item.Label);

	float fRows = (float)(double)(this->m_Items.size() + 1);

	this->m_List->SetSize(this->m_ItemStyle.fWidth, fRows * (this->m_List->m_fSpacing + this->m_ItemStyle.fHeight) - this->m_List->m_fSpacing);
}

// dump 10D98C50
void UIDropDown::Layout()
{
	this->m_List->Layout();
}

// dump 10D98C60
void UIDropDown::Clear()
{
	this->m_Items.clear();
	this->m_List->Clear(false);

	this->m_iSelected = -1;
	this->m_iValue = -1;

	if (this->m_Label != NULL)
	{
		this->m_Label->SetText(std::string());
	}
}

// dump 10D98D50: the selected item, the first one when none is selected (the dump does not check an empty list: its callers
// always have items; an empty item is returned here)
UI_DROPDOWN_ITEM UIDropDown::GetSelectedItem()
{
	if (this->m_Items.empty() != false)
	{
		return UI_DROPDOWN_ITEM();
	}

	return this->m_Items[(this->m_iSelected >= 0) ? this->m_iSelected : 0];
}

// dump 10D99040: an unknown value changes nothing
void UIDropDown::Select(int iValue)
{
	for (size_t n = 0; n < this->m_Items.size(); n++)
	{
		if (this->m_Items[n].iValue == iValue)
		{
			this->m_iValue = iValue;
			this->m_iSelected = (int)n;

			if (this->m_Label != NULL)
			{
				this->m_Label->SetText(std::string(this->m_Items[n].Label->m_strText));
			}

			this->m_bOpen = false;
			return;
		}
	}
}

// dump 10D8F910
void UIDropDown::SetCallback(std::function<void()> Callback)
{
	this->m_Callback = Callback;
}

// dump 10D991E0: with the list open, the item under the mouse shows the hover image and a click selects it; the result is the
// list open with items
bool UIDropDown::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_bOpen == false || this->m_Items.empty() != false)
	{
		return false;
	}

	const size_t iItemCount = this->m_Items.size();

	for (size_t n = 0; n < iItemCount && n < this->m_Items.size(); n++)
	{
		const UI_DROPDOWN_ITEM Item = this->m_Items[n];
		UILabel* lpLabel = Item.Label.get();

		bool bOver = lpLabel->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);

		lpLabel->m_fImageU = this->m_HoverStyle.fU;
		lpLabel->m_fImageV = this->m_HoverStyle.fV;
		lpLabel->m_fImageUWidth = this->m_HoverStyle.fUWidth;
		lpLabel->m_fImageVHeight = this->m_HoverStyle.fVHeight;
		lpLabel->m_fImageWidth = this->m_HoverStyle.fWidth;
		lpLabel->m_fImageHeight = this->m_HoverStyle.fHeight;

		if (bOver != false)
		{
			lpLabel->m_iImage = UI_DROPDOWN_BITMAP;

			if (uMsg == WM_LBUTTONDOWN)
			{
				this->Select(Item.iValue);

				if (this->m_Callback)
				{
					this->m_Callback();
				}
			}
		}
		else
		{
			lpLabel->m_iImage = 0;
		}
	}

	return true;
}
