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

#include <Corrade/Containers/Function.h>
#include <Corrade/Utility/Arguments.h>
#include <Magnum/DebugTools/FrameProfiler.h>
#include <Magnum/Math/Color.h>
#include <Magnum/Math/TimeStl.h>
#include <Magnum/GL/DefaultFramebuffer.h>
#include <Magnum/GL/Extensions.h>
#include <Magnum/GL/Framebuffer.h>
#include <Magnum/GL/Renderer.h>
#ifdef CORRADE_TARGET_EMSCRIPTEN
#include <Magnum/Platform/EmscriptenApplication.h>
#else
#include <Magnum/Platform/Sdl2Application.h>
#endif
#include <Magnum/Text/Alignment.h>

#include "Magnum/Ui/AbstractTheme.hpp" /* for DebugLayer style names */
#include "Magnum/Ui/Anchor.h"
#include "Magnum/Ui/Application.h"
#include "Magnum/Ui/BaseLayer.h" /* for DebugLayer style names */
#include "Magnum/Ui/EventLayer.h" /* for DebugLayer style names */
#include "Magnum/Ui/Button.h"
#include "Magnum/Ui/DebugLayerGL.h"
#include "Magnum/Ui/Event.h"
#include "Magnum/Ui/Icon.h"
#include "Magnum/Ui/Input.h"
#include "Magnum/Ui/Label.h"
#include "Magnum/Ui/LayoutLayer.h" /* for DebugLayer style names */
#include "Magnum/Ui/NodeFlags.h"
#include "Magnum/Ui/Panel.h"
#include "Magnum/Ui/RendererGL.h"
#include "Magnum/Ui/SnapLayout.h"
#include "Magnum/Ui/SnapLayouter.h"
#include "Magnum/Ui/TextLayer.h" /* for DebugLayer style names */
#include "Magnum/Ui/TextProperties.h"
#include "Magnum/Ui/Theme.h"
#include "Magnum/Ui/UserInterfaceGL.h"

namespace Magnum {

/** @page magnum-ui-gallery Magnum::Ui Gallery
@brief Showcases widgets and features provided by @ref Magnum::Ui

@m_footernavigation
@m_keywords{magnum-ui-gallery ui-gallery}

@image html ui-gallery.png width=400px

@m_div{m-button m-primary} <a href="https://magnum.graphics/showcase/magnum-ui-gallery/">@m_div{m-big}Live web version @m_enddiv @m_div{m-small} uses WebAssembly & WebGL 2 @m_enddiv </a> @m_enddiv

This app is built if both `MAGNUM_WITH_UI` and `MAGNUM_WITH_UI_GALLERY` is
enabled when building Magnum Extras. To use this app with CMake, you need to
request the `ui-gallery` component of the `MagnumExtras` package and use the
`MagnumExtras::ui-gallery` target for example in a custom command:

@code{.cmake}
find_package(MagnumExtras REQUIRED ui-gallery)

add_custom_command(OUTPUT ... COMMAND MagnumExtras::ui-gallery ...)
@endcode

@section magnum-ui-gallery-controls Controls

-   @m_class{m-label m-warning} **Ctrl**
    @m_class{m-label m-default} **right mouse button** (or
    @m_class{m-label m-warning} **Ctrl** @m_class{m-label m-default} **pen eraser**
    in case of a pen input) highlights a node under cursor using
    @ref Ui::DebugLayer if the `--debug` option is enabled, printing its
    details to the console

@section magnum-ui-gallery-usage Usage

@code{.sh}
magnum-ui-gallery [--magnum-...] [-h|--help] [--subdivided-quads]
    [--animations all|essential|none] [--no-background-blur] [--profile]
    [--debug] [--no-vsync]
@endcode

Arguments:

-   `-h`, `--help` --- display this help message and exit
-   `--subdivided-quads` --- enable
    @ref Ui::BaseLayerSharedFlag::SubdividedQuads
-   `--animations all|essential|none` --- enable animations (default: `all`)
-   `--no-background-blur` -- disable background blur
-   `--profile` --- enable frame profiling using
    @ref DebugTools::FrameProfilerGL printed to the console
-   `--debug` --- enable @ref Ui::DebugLayer for node inspection
-   `--no-vsync` --- disable VSync for frame profiling
-   `--magnum-...` --- engine-specific options (see
    @ref GL-Context-usage-command-line for details)
*/

namespace {

using namespace Containers::Literals;
using namespace Math::Literals;

class UiGallery: public Platform::Application {
    public:
        explicit UiGallery(const Arguments& arguments);

    private:
        void viewportEvent(ViewportEvent& event) override;
        void drawEvent() override;
        void pointerPressEvent(PointerEvent& event) override;
        void pointerReleaseEvent(PointerEvent& event) override;
        void pointerMoveEvent(PointerMoveEvent& event) override;
        void scrollEvent(ScrollEvent& event) override;
        void keyPressEvent(KeyEvent& event) override;
        void keyReleaseEvent(KeyEvent& event) override;
        void textInputEvent(TextInputEvent& event) override;

        Ui::UserInterfaceGL _ui{NoCreate};

        DebugTools::FrameProfilerGL _profiler;
};

Nanoseconds now() {
    return Nanoseconds{std::chrono::steady_clock::now()};
}

UiGallery::UiGallery(const Arguments& arguments): Platform::Application{arguments, NoCreate} {
    Utility::Arguments args;
    args.addBooleanOption("subdivided-quads").setHelp("subdivided-quads", "enable BaseLayerSharedFlag::SubdividedQuads")
        .addOption("animations", "all").setHelp("animations", "enable animations", "all|essential|none")
        .addBooleanOption("no-background-blur").setHelp("no-background-blur", "disable background blur")
        .addBooleanOption("profile").setHelp("profile", "enable frame profiling printed to the console")
        .addBooleanOption("debug").setHelp("debug", "enable debug layer for node inspection")
        #ifndef CORRADE_TARGET_EMSCRIPTEN
        .addBooleanOption("no-vsync").setHelp("no-vsync", "disable VSync for frame profiling")
        #endif
        .addSkippedPrefix("magnum", "engine-specific options")
        .parse(arguments.argc, arguments.argv);

    Ui::DarkTheme::Features features;
    {
        const Containers::StringView animations = args.value<Containers::StringView>("animations");
        if(animations == "all"_s)
            features |= Ui::DarkTheme::Feature::Animations;
        else if(animations == "essential"_s)
            features |= Ui::DarkTheme::Feature::EssentialAnimations;
        else if(animations != "none"_s)
            Fatal{} << "Expected --animations to be all, essential or none but got" << animations;
    }
    if(!args.isSet("no-background-blur"))
        features |= Ui::DarkTheme::Feature::BackgroundBlur;

    /* Create a GL context and the UI after the arguments were parsed to not
       have a flickering window and console noise if --help is requested,
       parsing fails, etc. */
    create(Configuration{}
        .setTitle("Magnum::Ui Gallery"_s)
        .addWindowFlags(WindowFlag::Resizable));

    _ui.create(*this, Ui::DarkTheme{features});

    /* Set up the profiler, if enabled */
    if(args.isSet("profile")) {
        _profiler.setup(
            DebugTools::FrameProfilerGL::Value::FrameTime|
            DebugTools::FrameProfilerGL::Value::CpuDuration|(
                #ifndef MAGNUM_TARGET_GLES
                GL::Context::current().isExtensionSupported<GL::Extensions::ARB::timer_query>()
                #elif !defined(MAGNUM_TARGET_WEBGL)
                GL::Context::current().isExtensionSupported<GL::Extensions::EXT::disjoint_timer_query>()
                #else
                GL::Context::current().isExtensionSupported<GL::Extensions::EXT::disjoint_timer_query_webgl2>()
                #endif
                ?
                    DebugTools::FrameProfilerGL::Value::GpuDuration : DebugTools::FrameProfilerGL::Values{}),
            50);
    }

    /* Wrap everything in a single panel to get some basic paddings and such */
    Ui::Panel panel{Ui::NonOwned, Ui::SnapLayout::snapRoot(_ui, Ui::Snap::Fill)};
    Ui::SnapLayoutColumnFill root = panel.contents();

    /* Buttons */
    Ui::label(root.child(),
        "Buttons", Text::Alignment::MiddleLeft, Ui::LabelStyle::Dim);
    {
        Ui::SnapLayoutRow row = root.child();
        Ui::button(row.child(),
            "Default", nullptr, Ui::ButtonStyle::Default);
        Ui::button(row.child(),
            "Primary", nullptr, Ui::ButtonStyle::Primary);
        Ui::button(row.child(),
            Ui::Icon::Yes, "Success", nullptr, Ui::ButtonStyle::Success);
        Ui::button(row.child(),
            Ui::Icon::No, "Warning", nullptr, Ui::ButtonStyle::Warning);
        Ui::button(row.child(),
            Ui::Icon::No, "Danger", nullptr, Ui::ButtonStyle::Danger);
        Ui::button(row.child(),
            "Info", nullptr, Ui::ButtonStyle::Info);
        Ui::button(row.child(),
            "Dim", nullptr, Ui::ButtonStyle::Dim);
        Ui::button(row.child(),
            Ui::Icon::Yes, "Flat", nullptr, Ui::ButtonStyle::Flat);
    } {
        Ui::SnapLayoutRow row = root.child({}, Ui::NodeFlag::Disabled);
        Ui::button(row.child(),
            "Default", nullptr, Ui::ButtonStyle::Default);
        Ui::button(row.child(),
            "Primary", nullptr, Ui::ButtonStyle::Primary);
        Ui::button(row.child(),
            Ui::Icon::Yes, "Success", nullptr, Ui::ButtonStyle::Success);
        Ui::button(row.child(),
            Ui::Icon::No, "Warning", nullptr, Ui::ButtonStyle::Warning);
        Ui::button(row.child(),
            Ui::Icon::No, "Danger", nullptr, Ui::ButtonStyle::Danger);
        Ui::button(row.child(),
            "Info", nullptr, Ui::ButtonStyle::Info);
        Ui::button(row.child(),
            "Dim", nullptr, Ui::ButtonStyle::Dim);
        Ui::button(row.child(),
            Ui::Icon::Yes, "Flat", nullptr, Ui::ButtonStyle::Flat);
    }

    /* Labels */
    Ui::label(root.child(),
        "Labels", Text::Alignment::MiddleLeft, Ui::LabelStyle::Dim);
    {
        Ui::SnapLayoutRow row = root.child();
        Ui::label(row.child(),
            "Default", Ui::LabelStyle::Default);
        Ui::label(row.child(),
            "Primary", Ui::LabelStyle::Primary);
        Ui::label(row.child(),
            "Success", Ui::LabelStyle::Success);
        Ui::label(row.child(),
            "Warning", Ui::LabelStyle::Warning);
        Ui::label(row.child(),
            "Danger", Ui::LabelStyle::Danger);
        Ui::label(row.child(),
            "Info", Ui::LabelStyle::Info);
        Ui::label(row.child(),
            "Dim", Ui::LabelStyle::Dim);
        Ui::label(row.child(),
            "Title", Ui::LabelStyle::Title);
    } {
        Ui::SnapLayoutRow row = root.child({}, Ui::NodeFlag::Disabled);
        Ui::label(row.child(),
            "Default", Ui::LabelStyle::Default);
        Ui::label(row.child(),
            "Primary", Ui::LabelStyle::Primary);
        Ui::label(row.child(),
            "Success", Ui::LabelStyle::Success);
        Ui::label(row.child(),
            "Warning", Ui::LabelStyle::Warning);
        Ui::label(row.child(),
            "Danger", Ui::LabelStyle::Danger);
        Ui::label(row.child(),
            "Info", Ui::LabelStyle::Info);
        Ui::label(row.child(),
            "Dim", Ui::LabelStyle::Dim);
        Ui::label(row.child(),
            "Title", Ui::LabelStyle::Title);
    }

    /* Inputs */
    Ui::label(root.child(),
        "Inputs", Text::Alignment::MiddleLeft, Ui::LabelStyle::Dim);
    {
        Ui::SnapLayoutRow row = root.child();
        Ui::Input inputDefault{row.child({128.0f, 0.0f}),
            "Default", Ui::InputStyle::Default};
        Ui::Input inputSuccess{row.child({128.0f, 0.0f}),
            "Success", Ui::InputStyle::Success};
        Ui::Input inputWarning{row.child({128.0f, 0.0f}),
            "Warning", Ui::InputStyle::Warning};
        Ui::Input inputDanger{row.child({128.0f, 0.0f}),
            "Danger", Ui::InputStyle::Danger};
        Ui::Input inputFlat{row.child({128.0f, 0.0f}),
            "Flat", Ui::InputStyle::Flat};

        /** @todo provide some APIs on the Input directly */
        _ui.textLayer().setCursor(inputDefault.textData(), 7, 2);
        _ui.textLayer().setCursor(inputSuccess.textData(), 3, 6);
        _ui.textLayer().setCursor(inputWarning.textData(), 7, 0);
        _ui.textLayer().setCursor(inputDanger.textData(), 0, 3);
        _ui.textLayer().setCursor(inputFlat.textData(), 3, 1);
        inputDefault.release();
        inputSuccess.release();
        inputWarning.release();
        inputDanger.release();
        inputFlat.release();
    } {
        Ui::SnapLayoutRow row = root.child({}, Ui::NodeFlag::Disabled);
        Ui::Input{row.child({128.0f, 0.0f}),
            "Default", Ui::InputStyle::Default}.release();
        Ui::Input{row.child({128.0f, 0.0f}),
            "Succes", Ui::InputStyle::Success}.release();
        Ui::Input{row.child({128.0f, 0.0f}),
            "Warning", Ui::InputStyle::Warning}.release();
        Ui::Input{row.child({128.0f, 0.0f}),
            "Danger", Ui::InputStyle::Danger}.release();
        Ui::Input{row.child({128.0f, 0.0f}),
            "Flat", Ui::InputStyle::Flat}.release();
    } {
        Ui::SnapLayoutRow row = root.child();
        Ui::PasswordInput inputDefault{row.child({128.0f, 0.0f}),
            "Default", Ui::InputStyle::Default};
        Ui::PasswordInput inputSuccess{row.child({128.0f, 0.0f}),
            "Success", Ui::InputStyle::Success};
        Ui::PasswordInput inputWarning{row.child({128.0f, 0.0f}),
            "Warning", Ui::InputStyle::Warning};
        Ui::PasswordInput inputDanger{row.child({128.0f, 0.0f}),
            "Danger", Ui::InputStyle::Danger};
        Ui::PasswordInput inputFlat{row.child({128.0f, 0.0f}),
            "Flat", Ui::InputStyle::Flat};

        /** @todo provide some APIs on the Input directly */
        _ui.textLayer().setCursor(inputDefault.textData(), 7, 2);
        _ui.textLayer().setCursor(inputSuccess.textData(), 3, 6);
        _ui.textLayer().setCursor(inputWarning.textData(), 7, 0);
        _ui.textLayer().setCursor(inputDanger.textData(), 0, 3);
        _ui.textLayer().setCursor(inputFlat.textData(), 3, 1);
        inputDefault.release();
        inputSuccess.release();
        inputWarning.release();
        inputDanger.release();
        inputFlat.release();
    } {
        Ui::SnapLayoutRow row = root.child({}, Ui::NodeFlag::Disabled);
        Ui::PasswordInput{row.child({128.0f, 0.0f}),
            "Default", Ui::InputStyle::Default}.release();
        Ui::PasswordInput{row.child({128.0f, 0.0f}),
            "Succes", Ui::InputStyle::Success}.release();
        Ui::PasswordInput{row.child({128.0f, 0.0f}),
            "Warning", Ui::InputStyle::Warning}.release();
        Ui::PasswordInput{row.child({128.0f, 0.0f}),
            "Danger", Ui::InputStyle::Danger}.release();
        Ui::PasswordInput{row.child({128.0f, 0.0f}),
            "Flat", Ui::InputStyle::Flat}.release();
    }

    #ifdef CORRADE_TARGET_EMSCRIPTEN
    /** @todo remove once inputs can do this on focus themselves,
        EmscriptenApplication otherwise doesn't accept any text input at all */
    startTextInput();
    #endif

    #ifndef CORRADE_TARGET_EMSCRIPTEN
    if(args.isSet("no-vsync"))
        setSwapInterval(0);
    #endif

    GL::Renderer::setClearColor(0x22272e_rgbf);
    GL::Renderer::enable(GL::Renderer::Feature::FaceCulling);
    GL::Renderer::setBlendFunction(GL::Renderer::BlendFunction::One, GL::Renderer::BlendFunction::OneMinusSourceAlpha);

    /* Debug layer and a floating node for showing debug output, hidden by
       default. Doxygen is confused about the includes, so exclude all this
       from its prying eyes. */
    #ifndef DOXYGEN_GENERATING_OUTPUT
    if(args.isSet("debug")) {
        Ui::DebugLayer& debugLayer = _ui.setLayerInstance(Containers::pointer<Ui::DebugLayerGL>(
            _ui.createLayer(),
            Ui::DebugLayerSource::NodeHierarchy|Ui::DebugLayerSource::NodeDataDetails,
            Ui::DebugLayerFlag::NodeInspect));
        /* If background blur isn't enabled in the builtin theme, the two
           layers alias each other */
        if(&_ui.backgroundLayer() != &_ui.baseLayer())
            debugLayer.setLayerName(_ui.backgroundLayer(), "Background", [](UnsignedInt style) -> Containers::StringView {
                switch(Ui::Implementation::BaseStyle(style)) {
                    #define _c(name, ...) case Ui::Implementation::BaseStyle::name: return #name;
                    #include "Magnum/Ui/Implementation/themeDarkBaseStyleUniforms.h"
                    #undef _c
                    case Ui::Implementation::BaseStyle::Count:
                        CORRADE_INTERNAL_ASSERT_UNREACHABLE();
                }
                CORRADE_INTERNAL_ASSERT_UNREACHABLE();
            });
        debugLayer.setLayerName(_ui.baseLayer(), "Base", [](UnsignedInt style) -> Containers::StringView {
            switch(Ui::Implementation::BaseStyle(style)) {
                #define _c(name, ...) case Ui::Implementation::BaseStyle::name: return #name;
                #include "Magnum/Ui/Implementation/themeDarkBaseStyleUniforms.h"
                #undef _c
                case Ui::Implementation::BaseStyle::Count:
                    CORRADE_INTERNAL_ASSERT_UNREACHABLE();
            }
            CORRADE_INTERNAL_ASSERT_UNREACHABLE();
        });
        debugLayer.setLayerName(_ui.textLayer(), "Text", [](UnsignedInt style) -> Containers::StringView {
            switch(Ui::Implementation::TextStyle(style)) {
                #define _c(name, ...) case Ui::Implementation::TextStyle::name: return #name;
                #include "Magnum/Ui/Implementation/themeDarkTextStyles.h"
                #undef _c
                case Ui::Implementation::TextStyle::Count:
                    CORRADE_INTERNAL_ASSERT_UNREACHABLE();
            }
            CORRADE_INTERNAL_ASSERT_UNREACHABLE();
        });
        debugLayer.setLayerName(_ui.eventLayer(), "Event");
        debugLayer.setLayerName(_ui.earlyEventLayer(), "Early event");
        debugLayer.setLayerName(_ui.layoutLayer(), "Layout", [](UnsignedInt style) -> Containers::StringView {
            switch(Ui::Implementation::LayoutStyle(style)) {
                #define _c(name, ...) case Ui::Implementation::LayoutStyle::name: return #name;
                #include "Magnum/Ui/Implementation/themeDarkLayoutStyles.h"
                #undef _c
                case Ui::Implementation::LayoutStyle::Count:
                    CORRADE_INTERNAL_ASSERT_UNREACHABLE();
            }
            CORRADE_INTERNAL_ASSERT_UNREACHABLE();
        });
    }
    #endif
}

void UiGallery::viewportEvent(ViewportEvent& event) {
    GL::defaultFramebuffer.setViewport({{}, event.framebufferSize()});

    _ui.setSize(event);
}

void UiGallery::drawEvent() {
    if(_ui.renderer().flags() >= Ui::RendererGL::Flag::CompositingFramebuffer)
        _ui.renderer().compositingFramebuffer().clear(GL::FramebufferClear::Color);
    else
        GL::defaultFramebuffer.clear(GL::FramebufferClear::Color);

    _profiler.beginFrame();

    _ui
        .advanceAnimations(now())
        .draw();

    _profiler.endFrame();

    _profiler.printStatistics(50);

    if(_ui.renderer().flags() >= Ui::RendererGL::Flag::CompositingFramebuffer)
        GL::AbstractFramebuffer::blit(
            _ui.renderer().compositingFramebuffer(),
            GL::defaultFramebuffer,
            GL::defaultFramebuffer.viewport(),
            GL::FramebufferBlit::Color);

    swapBuffers();
    if(_ui || _profiler.isEnabled())
        redraw();
}

void UiGallery::pointerPressEvent(PointerEvent& event) {
    _ui.pointerPressEvent(event, now());

    if(_ui)
        redraw();
}

void UiGallery::pointerReleaseEvent(PointerEvent& event) {
    _ui.pointerReleaseEvent(event, now());

    if(_ui)
        redraw();
}

void UiGallery::pointerMoveEvent(PointerMoveEvent& event) {
    _ui.pointerMoveEvent(event, now());

    if(_ui)
        redraw();
}

void UiGallery::scrollEvent(ScrollEvent& event) {
    _ui.scrollEvent(event, now());

    if(_ui)
        redraw();
}

void UiGallery::keyPressEvent(KeyEvent& event) {
    _ui.keyPressEvent(event, now());

    if(_ui)
        redraw();
}

void UiGallery::keyReleaseEvent(KeyEvent& event) {
    _ui.keyReleaseEvent(event, now());

    if(_ui)
        redraw();
}

void UiGallery::textInputEvent(TextInputEvent& event) {
    _ui.textInputEvent(event, now());

    if(_ui)
        redraw();
}

}}

MAGNUM_APPLICATION_MAIN(Magnum::UiGallery)
