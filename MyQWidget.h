#ifndef MyQWidget_H
#define MyQWidget_H
//--------------------------------------------------------------------------------------------------------------------------
#include <QApplication>
#include <QStyle>
#include <QScreen>
#include <QDebug>
#include <QStringList>
#include <QFontMetrics>
#include <QStyleOption>
#include <QRect>
#include <QPalette>
#include <QWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QToolButton>
#include <QBoxLayout>
#include <QAction>

#include "CodeMarkers.h"
//--------------------------------------------------------------------------------------------------------------------------

struct LineEdit_w_Clear;

struct MyQWidget
{
	inline static void ShowExtended(QWidget *widget, bool setActive);

	inline static void SetFontFamily(QWidget *obj, const QString &fontName);

	inline static void SetFontPointSize(QWidget *obj, int fontSize);
	inline static void SetFontPointSize(QAction *obj, int fontSize);
	/// increaseValue can be negative
	inline static void IncreaseFontPointSize(QWidget *obj, int increaseValue);

	inline static void SetTextColor_palette(QWidget *obj, const QColor &color);

	inline static void SetFontBold(QWidget *obj, bool enable);
	inline static void SetFontBold(QAction *obj, bool enable);
	/* Можно сделать шаблонную функцию, но тогда копилятор будет создавать функции для каждого потомка QWidget,
	 * а их очень много. Когда перейдем на С++ 20, попробовать через концепты этого избежать */

	inline static void SetFixedWidthAsTextIs(QPushButton* btn, const QString& text);

	inline static void AdjustWidgetPosition(QWidget *widget, int edgeDistance = 0);
	inline static void MoveInCenter(QWidget *widgetToMove, QWidget *centerOfWidget);

	inline static QScreen* WidgetScreen(QWidget *widget);
	// когда перейдем на Qt 6 можно будет удалить, там есть готовая

	/// params can be empty
	inline static LineEdit_w_Clear LineEdit_w_Clear_create(std::function<void(const QString &text)> textChanged);
};

//--------------------------------------------------------------------------------------------------------------------------

struct LineEdit_w_Clear
{
	QHBoxLayout *hlo;
	QLineEdit	*lineEdit;
	QToolButton *button;

	///\brief Creates QHBoxLayout with lineEdit and button;
	/// if textChanged is valid, connects textChanged as lineEdit textChanged slot;
	/// button clears text in lineEdit
	LineEdit_w_Clear(std::function<void(const QString &text)> textChanged)
	{
		hlo = new QHBoxLayout;
		hlo->setContentsMargins(0,0,0,0);
		hlo->setSpacing(0);

		// Search
		lineEdit = new QLineEdit;
		hlo->addWidget(lineEdit);
		if(textChanged) QObject::connect(lineEdit , &QLineEdit::textChanged, lineEdit, textChanged);

		// Clear
		button = new QToolButton;
		button->setIcon(QApplication::style()->standardIcon(QStyle::StandardPixmap::SP_TitleBarCloseButton));
		hlo->addWidget(button);
		QObject::connect(button, &QAbstractButton::clicked, lineEdit, [lineEdit = lineEdit](){ lineEdit->clear(); });
		// lineEdit = lineEdit нужно, this нельзя, потому что объект LineEdit_w_Clear может быть временным
	}
};

//--------------------------------------------------------------------------------------------------------------------------

void MyQWidget::ShowExtended(QWidget *widget, bool setActive)
{
	widget->show(); // если окно свернуто в трей, если нет - вреда нет

	auto state = widget->windowState();
	state.setFlag(Qt::WindowMinimized, false);				// если окно свернуто в плашку, если нет - вреда нет
	if(setActive) state.setFlag(Qt::WindowActive, true);	// для активации
	widget->setWindowState(state);

	if(setActive) widget->activateWindow(); // для активации, setFlag Qt::WindowActive выше не достаточно
}

void MyQWidget::SetFontFamily(QWidget *obj, const QString &fontName)
{
	auto font = obj->font();
	font.setFamily(fontName);
	obj->setFont(font);
}

void MyQWidget::SetFontPointSize(QWidget *obj, int fontSize)
{
	auto font = obj->font();
	font.setPointSize(fontSize);
	obj->setFont(font);
}

void MyQWidget::SetFontPointSize(QAction *obj, int fontSize)
{
	if(0) CodeMarkers::to_do_with_cpp20("перейти на шаблон с концептом, см. комментарий в классе");
	auto font = obj->font();
	font.setPointSize(fontSize);
	obj->setFont(font);
}

void MyQWidget::IncreaseFontPointSize(QWidget *obj, int increaseValue)
{
	auto font = obj->font();
	font.setPointSize(font.pointSize()+increaseValue);
	obj->setFont(font);
}

void MyQWidget::SetTextColor_palette(QWidget *obj, const QColor &color)
{
	QPalette palette = obj->palette();
	palette.setColor(QPalette::Text, color);
	obj->setPalette(palette);
}

void MyQWidget::SetFontBold(QWidget *obj, bool enable)
{
	auto font = obj->font();
	font.setBold(enable);
	obj->setFont(font);
}

void MyQWidget::SetFontBold(QAction *obj, bool enable)
{
	auto font = obj->font();
	font.setBold(enable);
	obj->setFont(font);
}

void MyQWidget::SetFixedWidthAsTextIs(QPushButton *btn, const QString &text)
{
	QFontMetrics fm(btn->font());
	// Qt::TextShowMnemonic учитывает символ '&' (горячую клавишу), если он есть в тексте
	QSize textSize = fm.size(Qt::TextShowMnemonic, text);

	QStyleOptionButton opt;
	opt.initFrom(btn);
	opt.text = text;
	// Если у кнопки есть иконка или меню, стоит скопировать и их, чтобы стиль учел место:
	opt.icon = btn->icon();
	opt.iconSize = btn->iconSize();
	if (btn->menu()) {
		opt.features |= QStyleOptionButton::HasMenu;
	}

	QSize finalSize = btn->style()->sizeFromContents(
		QStyle::CT_PushButton,
		&opt,
		textSize,
		btn
	);

	btn->setFixedWidth(finalSize.width());
}

void MyQWidget::AdjustWidgetPosition(QWidget *widget, int edgeDistance) {
	// Получаем текущую позицию виджета
	QPoint pos = widget->pos();

	// Получаем экран, на котором находится виджет
	QScreen *screen = QApplication::screenAt(pos);
	if(!screen) screen = QApplication::primaryScreen();

	if(screen) {
		QRect screenGeometry = screen->geometry();

		// Проверяем, выходит ли виджет за границы экрана
		if(pos.x() < screenGeometry.left()+ edgeDistance) {
			pos.setX(screenGeometry.left() + edgeDistance);
		} else if (pos.x() + widget->width() > screenGeometry.right() - edgeDistance) {
			pos.setX(screenGeometry.right() - widget->width() - edgeDistance);
		}

		if(pos.y() < screenGeometry.top() + edgeDistance) {
			pos.setY(screenGeometry.top() + edgeDistance);
		} else if (pos.y() + widget->height() > screenGeometry.bottom() - edgeDistance) {
			pos.setY(screenGeometry.bottom() - widget->height() - edgeDistance);
		}

		// Устанавливаем новую позицию виджета
		widget->move(pos);
	}
}

void MyQWidget::MoveInCenter(QWidget *widgetToMove, QWidget *centerOfWidget)
{
	QPoint parentCenter = centerOfWidget->mapToGlobal(centerOfWidget->rect().center());
	QPoint targetPos = parentCenter - QPoint(widgetToMove->width() / 2, widgetToMove->height() / 2);
	widgetToMove->move(targetPos);
}

QScreen *MyQWidget::WidgetScreen(QWidget *widget)
{
	auto currentPos = widget->pos();
	QList<QScreen*> screens = QApplication::screens();
	QScreen* widgetScreen {};
	for (auto &screen : screens) {
		QRect screenGeometry = screen->geometry();

		// Проверяем, находится ли виджет на текущем экране
		if (screenGeometry.contains(currentPos)) { widgetScreen = screen; }
	}
	return widgetScreen;
}

LineEdit_w_Clear MyQWidget::LineEdit_w_Clear_create(std::function<void (const QString &)> textChanged)
{
	return LineEdit_w_Clear(textChanged);
}

//--------------------------------------------------------------------------------------------------------------------------
#endif
//--------------------------------------------------------------------------------------------------------------------------
