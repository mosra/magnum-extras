#ifndef Magnum_Ui_Window_h
#define Magnum_Ui_Window_h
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

/** @file
 * @brief Class @ref Magnum::Ui::Window, enum @ref Magnum::Ui::WindowFlag, enum set @ref Magnum::Ui::WindowFlags
 * @m_since_latest_{extras}
 */

#include <Corrade/Containers/EnumSet.h>
#include <Corrade/Utility/Macros.h> /* CORRADE_NODISCARD() */

#include "Magnum/Ui/Widget.h"

namespace Magnum { namespace Ui {

/**
@brief Window flag
@m_since_latest_{extras}

@see @ref WindowFlags, @ref Window
*/
enum class WindowFlag: UnsignedByte {
    /*  The window can be moved by dragging the title bar */
    Draggable = 1 << 0,

    /**
     * The window can be closed.
     *
     * By default, closing the window only removes it from the
     * @ref Ui-AbstractUserInterface-nodes-order "top-level node hierarchy" and
     * the window can be restored by calling @ref Window::raise(). Use
     * @ref Window::onClose() if you need to perform an additional action such
     * as destructing the widget altogether.
     * @see @ref Window::close()
     */
    Closeable = 1 << 1,

    /**
     * The window can be collapsed to just the title bar alone.
     * @see @ref Window::setCollapsed()
     */
    Collapsible = 1 << 2,
};

/**
@debugoperatorenum{WindowFlag}
@m_since_latest_{extras}
*/
MAGNUM_UI_EXPORT Debug& operator<<(Debug& debug, WindowFlag value);

/**
@brief Window flags
@m_since_latest_{extras}

@see @ref Window
*/
typedef Containers::EnumSet<WindowFlag> WindowFlags;

/**
@debugoperatorenum{WindowFlags}
@m_since_latest_{extras}
*/
MAGNUM_UI_EXPORT Debug& operator<<(Debug& debug, WindowFlags value);

CORRADE_ENUMSET_OPERATORS(WindowFlags)

/**
@brief Window widget
@m_since_latest_{extras}
*/
class MAGNUM_UI_EXPORT Window: public Widget {
    public:
        /**
         * @brief Construct with a title icon and label
         * @param anchor            Positioning anchor
         * @param icon              Title icon
         * @param label             Title label
         * @param labelProperties   Title label shaping and layouting
         *      properties
         * @param flags             Window flags
         *
         * Expects that the @p anchor represents a root node. Passing
         * @ref Icon::None is equivalent to calling the
         * @ref Window(Anchor, Containers::StringView, const TextProperties&, WindowFlags)
         * constructor.
         */
        explicit Window(Anchor anchor, Icon icon, Containers::StringView label, const TextProperties& labelProperties, WindowFlags flags = {});
        /** @overload */
        explicit Window(Anchor anchor, Icon icon, Containers::StringView label, WindowFlags flags = {});

        /**
         * @brief Construct with just a title label
         * @param anchor            Positioning anchor
         * @param label             Title label
         * @param labelProperties   Title label shaping and layouting
         *      properties
         * @param flags             Window flags
         *
         * Same as calling @ref Window(Anchor, Icon, Containers::StringView, const TextProperties&, WindowFlags)
         * with @ref Icon::None.
         */
        explicit Window(Anchor anchor, Containers::StringView label, const TextProperties& labelProperties, WindowFlags flags = {});
        /** @overload */
        explicit Window(Anchor anchor, Containers::StringView label, WindowFlags flags = {});

        /**
         * @brief Construct a non-owned window with a title icon and label
         *
         * Like @ref Window(Anchor, Icon, Containers::StringView, const TextProperties&, WindowFlags)
         * but the widget node doesn't get removed on destruction. Instead, it
         * gets removed either once any parent node is removed, or when
         * @ref AbstractUserInterface::removeNode() is explicitly called on
         * @ref node().
         * @see @ref isOwned()
         */
        explicit Window(NonOwnedT, Anchor anchor, Icon icon, Containers::StringView label, const TextProperties& labelProperties, WindowFlags flags = {});
        /** @overload */
        explicit Window(NonOwnedT, Anchor anchor, Icon icon, Containers::StringView label, WindowFlags flags = {});

        /**
         * @brief Construct a non-owned window with just a title label
         *
         * Like @ref Window(Anchor, Containers::StringView, const TextProperties&, WindowFlags)
         * but the widget node doesn't get removed on destruction. Instead, it
         * gets removed either once any parent node is removed, or when
         * @ref AbstractUserInterface::removeNode() is explicitly called on
         * @ref node().
         * @see @ref isOwned()
         */
        explicit Window(NonOwnedT, Anchor anchor, Containers::StringView label, const TextProperties& labelProperties, WindowFlags flags = {});
        /** @overload */
        explicit Window(NonOwnedT, Anchor anchor, Containers::StringView label, WindowFlags flags = {});

        /** @copydoc AbstractWidget::AbstractWidget(NoCreateT) */
        explicit Window(NoCreateT): Widget{NoCreate}, _icon{}, _closeButtonNode{}, _contentsNode{}, _titleBackgroundData{}, _iconData{}, _collapseButtonIconData{}, _labelData{} {}

        /**
         * @brief Flags
         *
         * Note that unlike with other widgets it's not possible to change the
         * flags after construction. You can however use @ref setCloseDisabled()
         * and @ref setCollapseDisabled() to selectively disable either button
         * if desirable.
         */
        WindowFlags flags() const { return _flags; }

        /**
         * @brief Contents
         *
         * Use the returned anchor to put widgets inside the window.
         */
        Anchor contents() const;

        /** @brief Title icon */
        Icon icon() const { return _icon; }

        /**
         * @brief Set title icon
         * @return Reference to self (for method chaining)
         *
         * Passing @ref Icon::None removes the icon.
         * @see @ref setLabel()
         */
        Window& setIcon(Icon icon);

        /**
         * @brief Set title label
         * @return Reference to self (for method chaining)
         *
         * @see @ref setIcon()
         */
        #ifdef DOXYGEN_GENERATING_OUTPUT
        Window& setLabel(Containers::StringView text, const TextProperties& textProperties = {});
        #else
        /* To avoid having to include TextProperties.h */
        Window& setLabel(Containers::StringView text, const TextProperties& textProperties);
        Window& setLabel(Containers::StringView text);
        #endif

        /**
         * @brief Raise the window
         * @return Reference to self (for method chaining)
         *
         * Puts the window to the front if it's not already and shows it if it
         * was closed either via the close button or using @ref close(). Note
         * that if the window was hidden using @ref setHidden() instead of
         * closing, it *doesn't* get unhidden, as that's considered to be an
         * independent operation.
         */
        Window& raise();

        /**
         * @brief Whether the window close button is disabled
         *
         * Expects that the window was created with @ref WindowFlag::Closeable
         * set.
         * @see @ref setCollapseDisabled(), @ref isCollapseDisabled()
         */
        bool isCloseDisabled() const;

        /**
         * @brief Disable or enable the window close button
         * @return Reference to self (for method chaining)
         *
         * Expects that the window was created with @ref WindowFlag::Closeable
         * set. Note that @ref close() works regardless of whether the close
         * button is disabled or not, this affects only user interaction within
         * the UI.
         * @see @ref setCloseDisabled(), @ref setDisabled()
         */
        Window& setCloseDisabled(bool disabled);

        /**
         * @brief Whether the window is closed
         *
         * Expects that the window was created with @ref WindowFlag::Closeable
         * set. Note that a window can be opened but invisible if it was hidden
         * with @ref setHidden(), those two operations are independent.
         * @see @ref close(), @ref raise()
         */
        bool isClosed() const;

        /**
         * @brief Close the window
         * @return Reference to self (for method chaining)
         *
         * Expects that the window was created with @ref WindowFlag::Closeable
         * set. You can show the window again and put it to the front using
         * @ref raise(). Note that the @ref onClose() callback isn't triggered
         * when calling this function, that's only done when closing the window
         * using the close button in the UI. This function also works
         * regardless of whether the close button is disabled or not. Note also
         * that this operation is independent from making the window invisible
         * using @ref setHidden().
         * @see @ref setCollapsed(), @ref isCloseDisabled()
         */
        Window& close();

        /**
         * @brief Connect to the window being closed
         * @return New data handle
         *
         * Expects that the window was created with @ref WindowFlag::Closeable
         * set and that the @p function is not @cpp nullptr @ce. Unless
         * explicitly removed through the returned @ref DataHandle, the
         * callback is active until the button itself is removed. See
         * @ref onCloseScoped() for an alternative.
         *
         * Subsequent calls to this function don't replace existing calls but
         * add to them. There is no guarantee on the order in which multiple
         * functions are called, it's however guaranteed that the equivalent of
         * @ref close() (i.e., resulting in @ref isClosed() being @cpp true @ce)
         * is performed internally before the user-supplied functions.
         *
         * Delegates to @ref EventLayer::onTapOrClick(), see its documentation
         * for detailed behavior description.
         */
        DataHandle onClose(Containers::Function<void()>&& function);

        /**
         * @brief Scoped connection to the window being closed
         * @return Event connection instance
         *
         * Expects that the window was created with @ref WindowFlag::Closeable
         * set and that the @p function is not @cpp nullptr @ce. Compared to
         * @ref onClose(), the callback is removed when the returned
         * @ref EventConnection is destructed.
         */
        CORRADE_NODISCARD("the call is removed when the returned EventConnection is destructed") EventConnection onCloseScoped(Containers::Function<void()>&& function);

        /**
         * @brief Whether the window collapse button is disabled
         *
         * Expects that the window was created with
         * @ref WindowFlag::Collapsible set.
         * @see @ref setCollapseDisabled(), @ref isCloseDisabled(),
         *      @ref isCollapsed()
         */
        bool isCollapseDisabled() const;

        /**
         * @brief Disable or enable the window collapse button
         * @return Reference to self (for method chaining)
         *
         * Expects that the window was created with
         * @ref WindowFlag::Collapsible set. Note that @ref setCollapsed()
         * works regardless of whether the close button is disabled or not,
         * this affects only user interaction within the UI.
         * @see @ref setCloseDisabled(), @ref setDisabled()
         */
        Window& setCollapseDisabled(bool disabled);

        /**
         * @brief Whether the window is collapsed
         *
         * Expects that the window was created with
         * @ref WindowFlag::Collapsible set. Returns @cpp true @ce if the
         * window was collapsed by either the collapse button or by calling
         * @ref setCollapsed() and wasn't expanded back yet, @cpp false @ce
         * otherwise.
         * @see @ref setCollapseDisabled(), @ref isCloseDisabled(),
         *      @ref isCollapsed()
         */
        bool isCollapsed() const;

        /**
         * @brief Collapse or expand the window
         * @return Reference to self (for method chaining)
         *
         * Expects that the window was created with
         * @ref WindowFlag::Collapsible set. Note that this function works
         * regardless of whether the collapse button is disabled or not.
         * @see @ref isCollapseDisabled(), @ref close(), @ref raise()
         */
        Window& setCollapsed(bool collapsed);

        /**
         * @brief Title close button node or @ref NodeHandle::Null
         *
         * Exposed mainly for testing purposes, not meant to be modified
         * directly.
         */
        NodeHandle closeButtonNode() const { return _closeButtonNode; }

        /**
         * @brief Contents node
         *
         * Exposed mainly for testing purposes, not meant to be modified
         * directly.
         */
        NodeHandle contentsNode() const { return _contentsNode; }

        /**
         * @brief Title background data
         *
         * Exposed mainly for testing purposes, not meant to be modified
         * directly.
         */
        DataHandle titleBackgroundData() const;

        /**
         * @brief Title icon data or @ref DataHandle::Null
         *
         * Exposed mainly for testing purposes, not meant to be modified
         * directly.
         */
        DataHandle iconData() const;

        /**
         * @brief Title collapse button icon data or @ref DataHandle::Null
         *
         * Exposed mainly for testing purposes, not meant to be modified
         * directly.
         */
        DataHandle collapseButtonIconData() const;

        /**
         * @brief Title label data
         *
         * Exposed mainly for testing purposes, not meant to be modified
         * directly.
         */
        DataHandle labelData() const;

        #ifndef DOXYGEN_GENERATING_OUTPUT
        _MAGNUM_UI_WIDGET_SUBCLASS_IMPLEMENTATION(Window) /* LCOV_EXCL_LINE */
        #endif

    private:
        WindowFlags _flags;
        /* 3 bytes free */
        Icon _icon;
        NodeHandle _closeButtonNode,
            /* The collapse button node is not stored as it can be queried from
               _collapseButtonIconData */
            _contentsNode;
        LayerDataHandle _titleBackgroundData,
            _iconData,
            _collapseButtonIconData,
            _labelData;
};

}}

#endif
