/*
    This file is part of Magnum.

    Copyright © 2010, 2011, 2012, 2013, 2014, 2015, 2016, 2017, 2018, 2019,
                2020, 2021, 2022, 2023, 2024, 2025, 2026
              Vladimír Vondruš <mosra@centrum.cz>

    Permission is hereby granted, free of charge, to any person obtaining a
    copy of this software and associated documentation files (the "Software"),
    to deal in the Software without restriction, including without limitation
    the rights to use, copy, modify, merge, publish, distribute, sublicense,
    and/or sell copies of the Software, and to permit persons to whom the
    Software is furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included
    in all copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
    THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
    FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
    DEALINGS IN THE SOFTWARE.
*/

#include "Window.h"

#include <Corrade/Containers/EnumSet.hpp>
#include <Corrade/Containers/Function.h>
#include <Corrade/Containers/StringView.h>
#include <Corrade/Utility/Assert.h>

#include "Magnum/Ui/AbstractTheme.hpp"
#include "Magnum/Ui/Anchor.h"
#include "Magnum/Ui/BaseLayer.h"
#include "Magnum/Ui/EventLayer.h"
#include "Magnum/Ui/Handle.h"
#include "Magnum/Ui/Icon.h"
#include "Magnum/Ui/LayoutLayer.h"
#include "Magnum/Ui/NodeFlags.h"
#include "Magnum/Ui/SnapLayout.h"
#include "Magnum/Ui/SnapLayouter.h"
#include "Magnum/Ui/TextLayer.h"
#include "Magnum/Ui/TextProperties.h"
#include "Magnum/Ui/UserInterface.h"

namespace Magnum { namespace Ui {

Debug& operator<<(Debug& debug, const WindowFlag value) {
    debug << "Ui::WindowFlag" << Debug::nospace;

    switch(value) {
        /* LCOV_EXCL_START */
        #define _c(value) case WindowFlag::value: return debug << "::" #value;
        _c(Draggable)
        _c(Collapsible)
        _c(Closeable)
        #undef _c
        /* LCOV_EXCL_STOP */
    }

    return debug << "(" << Debug::nospace << Debug::hex << UnsignedByte(value) << Debug::nospace << ")";
}

Debug& operator<<(Debug& debug, const WindowFlags value) {
    return Containers::enumSetDebugOutput(debug, value, "Ui::WindowFlags{}", {
        WindowFlag::Draggable,
        WindowFlag::Closeable,
        WindowFlag::Collapsible,
    });
}

using Implementation::BaseStyle;
using Implementation::TextStyle;
using Implementation::LayoutStyle;

namespace {

/* Common code for the collapse button callback and Window::setCollapsed() */
void setCollapsedInternal(UserInterface& ui, const NodeHandle contentsNode, const LayerDataHandle titleBackgroundData, const LayerDataHandle collapseButtonIconData, const WindowFlags flags, const bool collapsed) {
    ui.setNodeFlags(contentsNode, NodeFlag::Hidden, collapsed);
    ui.backgroundLayer().transitionStyle(titleBackgroundData, collapsed ?
        (flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggableCollapsed : BaseStyle::WindowTitleCollapsed) :
        (flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggable : BaseStyle::WindowTitle));
    ui.textLayer().setGlyph(collapseButtonIconData, collapsed ? Icon::Down : Icon::Up, {});
}

}

Window::Window(const Anchor anchor, const Icon icon, const Containers::StringView label, const TextProperties& labelProperties, const WindowFlags flags): Widget{anchor}, _flags{flags} {
    CORRADE_ASSERT(anchor.ui().nodeParent(anchor) == NodeHandle::Null,
        "Ui::Window: can only be a root widget", );

    /* Turn this node into a column layout, if not already */
    SnapLayoutColumnFill layout{anchor};

    /* Window title containing an icon, label and buttons. The node and
       LayoutLayer data aren't stored because currently they're never
       updated. */
    SnapLayoutRow titleNode = layout.child();
    /* Creating a child row/column layout implicitly enables PropagateMargin,
       we don't want that in this particular case */
    /** @todo better idea how to do this? */
    titleNode.clearFlags(SnapLayoutFlag::PropagateMargin);
    /* If the window is not draggable, use a style that doesn't change on hover
       or press, as it'd otherwise would give a false impression that it can do
       something. */
    /** @todo if eventually allowing non-top-level windows, such as when making
        them dockable, this could use the baseLayer() instead to avoid
        processing a blur for the window area */
    _titleBackgroundData = dataHandleData(ui().backgroundLayer().create(flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggable : BaseStyle::WindowTitle, titleNode));
    ui().layoutLayer().create(LayoutStyle::WindowTitle, titleNode);

    /* Allow moving the window by dragging the title if desired */
    /** @todo ability to enable moving the whole window with a pointer
        fallthrough, once it's clear how it'd interact with scroll areas,
        sliders and such */
    if(flags >= WindowFlag::Draggable) {
        /** @todo clean this up once I can use C++14 named captures */
        UserInterface& ui = this->ui();
        const NodeHandle node = this->node();
        ui.eventLayer().onDrag(titleNode, [&ui, node](const Vector2& offset) {
            ui.setNodeOffset(node, ui.nodeOffset(node) + offset);
        });
    }

    /* Window contents, spanning the rest of the height. The BaseLayer and
       LayoutLayer data aren't stored because currently they're never
       updated. */
    _contentsNode = layout.child(Snap::FillY);
    ui().backgroundLayer().create(BaseStyle::WindowContents, _contentsNode);
    ui().layoutLayer().create(LayoutStyle::WindowContents, _contentsNode);

    /* Title collapse button on the left between the icon and label, if
       desired. The BaseLayer and LayoutLayer data aren't stored because
       currently they're never updated; TextLayer data is used for flipping the
       icon, and from that is also extracted the node. */
    /** @todo ability to collapse on middle press in addition to the button,
        needs EventLayer::onMiddlePress(), and maybe also some hover/pressed
        style for the window? although a middle press doesn't register as
        such... */
    if(flags >= WindowFlag::Collapsible) {
        const Anchor collapseButtonNode = titleNode.child();
        ui().baseLayer().create(BaseStyle::WindowButton, collapseButtonNode);
        _collapseButtonIconData = dataHandleData(ui().textLayer().createGlyph(TextStyle::WindowButton, Icon::Up, {}, collapseButtonNode));
        ui().layoutLayer().create(LayoutStyle::WindowButton, collapseButtonNode);

        {
            /** @todo clean this up once I can use C++14 named captures */
            UserInterface& ui = this->ui();
            const NodeHandle contentsNode = _contentsNode;
            const LayerDataHandle titleBackgroundData = _titleBackgroundData;
            const LayerDataHandle collapseButtonIconData = _collapseButtonIconData;
            /** @todo allocates on 32-bit, could not be if the UI was passed as
                an argument and the flags done as two different callbacks, one
                for draggable windows and one for non-draggable, turning the
                capture into just 12 bytes instead of 20 */
            ui.eventLayer().onTapOrClick(collapseButtonNode, [&ui, titleBackgroundData, collapseButtonIconData, contentsNode, flags]{
                setCollapsedInternal(ui, contentsNode, titleBackgroundData, collapseButtonIconData, flags, !(ui.nodeFlags(contentsNode) >= NodeFlag::Hidden));
            });
        }
    } else _collapseButtonIconData = LayerDataHandle::Null;

    /* Title label. Created even if the string is empty as windows without any
       label aren't a common use case. Stretching to the available width
       (except for icon or buttons). Not receiving any events in order for the
       whole title bar to be active for dragging. */
    {
        const Anchor labelNode = titleNode.child(Snap::FillX, {}, NodeFlag::NoEvents);
        _labelData = dataHandleData(ui().textLayer().create(TextStyle::WindowLabel, label, labelProperties, labelNode));
        ui().layoutLayer().create(LayoutStyle::WindowLabel, labelNode);
    }

    /* Title close button on the very right, if desired. The BaseLayer,
       TextLayer and LayoutLayer data aren't stored because currently they're
       never updated. */
    if(flags >= WindowFlag::Closeable) {
        _closeButtonNode = titleNode.child();
        ui().baseLayer().create(BaseStyle::WindowCloseButton, _closeButtonNode);
        ui().textLayer().createGlyph(TextStyle::WindowCloseButton, Icon::Close, {}, _closeButtonNode);
        ui().layoutLayer().create(LayoutStyle::WindowCloseButton, _closeButtonNode);

        {
            /** @todo clean this up once I can use C++14 named captures */
            UserInterface& ui = this->ui();
            const NodeHandle node = this->node();
            /* Using the early event layer because this needs to be done before
               any user onClose() callbacks */
            ui.earlyEventLayer().onTapOrClick(_closeButtonNode, [&ui, node] {
                ui.clearNodeOrder(node);
            });
        }
    } else _closeButtonNode = NodeHandle::Null;

    /* Window title icon on the very left. Calling a setter after everything
       else is set up as it inserts (or removes) a node depending on the icon
       being set. */
    _iconData = LayerDataHandle::Null;
    setIcon(icon);
}

Window::Window(const Anchor anchor, const Icon icon, const Containers::StringView label, const WindowFlags flags): Window{anchor, icon, label, {}, flags} {}

Window::Window(const Anchor anchor, const Containers::StringView label, const TextProperties& labelProperties, const WindowFlags flags): Window{anchor, Icon::None, label, labelProperties, flags} {}

Window::Window(const Anchor anchor, const Containers::StringView label, const WindowFlags flags): Window{anchor, label, {}, flags} {}

Window::Window(NonOwnedT, const Anchor anchor, const Icon icon, const Containers::StringView label, const TextProperties& labelProperties, const WindowFlags flags): Window{anchor, icon, label, labelProperties, flags} {
    makeNonOwned();
}

Window::Window(NonOwnedT, const Anchor anchor, const Icon icon, const Containers::StringView label, const WindowFlags flags): Window{anchor, icon, label, flags} {
    makeNonOwned();
}

Window::Window(NonOwnedT, const Anchor anchor, const Containers::StringView label, const TextProperties& labelProperties, const WindowFlags flags): Window{anchor, label, labelProperties, flags} {
    makeNonOwned();
}

Window::Window(NonOwnedT, const Anchor anchor, const Containers::StringView label, const WindowFlags flags): Window{anchor, label, flags} {
    makeNonOwned();
}

Anchor Window::contents() const {
    return {ui(), _contentsNode};
}

Window& Window::setIcon(Icon icon) {
    /* There's no icon yet, add one and add it as the first in the title
       layout */
    if(_iconData == LayerDataHandle::Null && icon != Icon::None) {
        const NodeHandle titleNode = ui().backgroundLayer().node(_titleBackgroundData);
        /* Similarly as the title label node, the icon also doesn't receive any
           events in order to be able to drag the window by clicking it */
        const NodeHandle iconNode = ui().createNode(titleNode, {}, {}, NodeFlag::NoEvents);
        ui().snapLayouter().add(iconNode,
        ui().snapLayouter().firstChild(ui().nodeUniqueLayout(titleNode, ui().snapLayouter())));
        _iconData = dataHandleData(ui().textLayer().createGlyph(TextStyle::WindowIcon, icon, {}, iconNode));
        ui().layoutLayer().create(LayoutStyle::WindowIcon, iconNode);

    /* There's an icon and we want to remove it. Simply remove the node, reset
       the member and let the UI deal with the rest. */
    } else if(_iconData != LayerDataHandle::Null && icon == Icon::None) {
        ui().removeNode(ui().textLayer().node(_iconData));
        _iconData = LayerDataHandle::Null;

    /* There's an icon and we just want to update it */
    } else if(_iconData != LayerDataHandle::Null && icon != Icon::None) {
        ui().textLayer().setGlyph(_iconData, icon, {});

    /* Otherwise there's no icon and we don't want to add one, nothing to do */
    } else CORRADE_INTERNAL_ASSERT(_iconData == LayerDataHandle::Null && icon == Icon::None);

    _icon = icon;
    return *this;
}

Window& Window::setLabel(const Containers::StringView text, const TextProperties& textProperties) {
    ui().textLayer().setText(_labelData, text, textProperties);
    return *this;
}

Window& Window::setLabel(const Containers::StringView text) {
    return setLabel(text, {});
}

Window& Window::raise() {
    ui().setNodeOrder(node(), NodeHandle::Null);
    return *this;
}

bool Window::isCloseDisabled() const {
    CORRADE_ASSERT(_flags >= WindowFlag::Closeable,
        "Ui::Window::isCloseDisabled():" << WindowFlag::Closeable << "not enabled", {});
    return ui().nodeFlags(_closeButtonNode) >= NodeFlag::Disabled;
}

Window& Window::setCloseDisabled(const bool disabled) {
    CORRADE_ASSERT(_flags >= WindowFlag::Closeable,
        "Ui::Window::setCloseDisabled():" << WindowFlag::Closeable << "not enabled", *this);
    ui().setNodeFlags(_closeButtonNode, NodeFlag::Disabled, disabled);
    return *this;
}

bool Window::isClosed() const {
    CORRADE_ASSERT(_flags >= WindowFlag::Closeable,
        "Ui::Window::isClosed():" << WindowFlag::Closeable << "not enabled", {});
    return !ui().isNodeOrdered(node());
}

Window& Window::close() {
    CORRADE_ASSERT(_flags >= WindowFlag::Closeable,
        "Ui::Window::close():" << WindowFlag::Closeable << "not enabled", *this);
    ui().clearNodeOrder(node());
    return *this;
}

DataHandle Window::onClose(Containers::Function<void()>&& function) {
    CORRADE_ASSERT(_flags >= WindowFlag::Closeable,
        "Ui::Window::onClose():" << WindowFlag::Closeable << "not enabled", {});
    CORRADE_ASSERT(function,
        "Ui::Window::onClose(): function is null", {});
    return ui().eventLayer().onTapOrClick(_closeButtonNode, Utility::move(function));
}

EventConnection Window::onCloseScoped(Containers::Function<void()>&& function) {
    CORRADE_ASSERT(_flags >= WindowFlag::Closeable,
        "Ui::Window::onCloseScoped():" << WindowFlag::Closeable << "not enabled", {});
    CORRADE_ASSERT(function,
        "Ui::Window::onCloseScoped(): function is null", {});
    return ui().eventLayer().onTapOrClickScoped(_closeButtonNode, Utility::move(function));
}

bool Window::isCollapseDisabled() const {
    CORRADE_ASSERT(_flags >= WindowFlag::Collapsible,
        "Ui::Window::isCollapseDisabled():" << WindowFlag::Collapsible << "not enabled", {});
    return ui().nodeFlags(ui().textLayer().node(_collapseButtonIconData)) >= NodeFlag::Disabled;
}

Window& Window::setCollapseDisabled(const bool disabled) {
    CORRADE_ASSERT(_flags >= WindowFlag::Collapsible,
        "Ui::Window::setCollapseDisabled():" << WindowFlag::Collapsible << "not enabled", *this);
    ui().setNodeFlags(ui().textLayer().node(_collapseButtonIconData), NodeFlag::Disabled, disabled);
    return *this;
}

bool Window::isCollapsed() const {
    CORRADE_ASSERT(_flags >= WindowFlag::Collapsible,
        "Ui::Window::isCollapsed():" << WindowFlag::Collapsible << "not enabled", {});
    return ui().nodeFlags(_contentsNode) >= NodeFlag::Hidden;
}

Window& Window::setCollapsed(const bool collapsed) {
    CORRADE_ASSERT(_flags >= WindowFlag::Collapsible,
        "Ui::Window::setCollapsed():" << WindowFlag::Collapsible << "not enabled", *this);
    setCollapsedInternal(ui(), _contentsNode, _titleBackgroundData, _collapseButtonIconData, _flags, collapsed);
    return *this;
}

DataHandle Window::titleBackgroundData() const {
    /* The background is implicitly from the background layer. It can be null
       only for a NoCreate'd instance, otherwise not. */
    return _titleBackgroundData == LayerDataHandle::Null ? DataHandle::Null :
        dataHandle(ui().backgroundLayer(), _titleBackgroundData);
}

DataHandle Window::iconData() const {
    /* The background is implicitly from the text layer */
    return _iconData == LayerDataHandle::Null ? DataHandle::Null :
        dataHandle(ui().textLayer(), _iconData);
}

DataHandle Window::collapseButtonIconData() const {
    /* The background is implicitly from the text layer */
    return _collapseButtonIconData == LayerDataHandle::Null ? DataHandle::Null :
        dataHandle(ui().textLayer(), _collapseButtonIconData);
}

DataHandle Window::labelData() const {
    /* The background is implicitly from the text layer */
    return _labelData == LayerDataHandle::Null ? DataHandle::Null :
        dataHandle(ui().textLayer(), _labelData);
}

}}
