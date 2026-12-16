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

#include "DebugLayer.h"

#include <Corrade/Containers/EnumSet.hpp>
#include <Corrade/Containers/GrowableArray.h>
#include <Corrade/Containers/StridedArrayView.h>
#include <Magnum/TextureTools/Sample.h>

#include "Magnum/Ui/AbstractAnimator.h"
#include "Magnum/Ui/AbstractLayouter.h"
#include "Magnum/Ui/Event.h"
#include "Magnum/Ui/NodeFlags.h"
#include "Magnum/Ui/UserInterface.h"
#include "Magnum/Ui/Implementation/debugLayerState.h"

namespace Magnum { namespace Ui {

using namespace Containers::Literals;
using namespace Math::Literals;

Debug& operator<<(Debug& debug, const DebugLayerSource value) {
    debug << "Ui::DebugLayerSource" << Debug::nospace;

    switch(value) {
        /* LCOV_EXCL_START */
        #define _c(value) case DebugLayerSource::value: return debug << "::" #value;
        _c(Nodes)
        _c(Layers)
        _c(Layouters)
        _c(Animators)
        _c(NodeOffsetSize)
        _c(NodeHierarchy)
        _c(NodeData)
        _c(NodeDataDetails)
        _c(NodeAnimations)
        _c(NodeAnimationDetails)
        _c(NodeLayouts)
        _c(NodeLayoutDetails)
        #undef _c
        /* LCOV_EXCL_STOP */
    }

    return debug << "(" << Debug::nospace << Debug::hex << UnsignedShort(value) << Debug::nospace << ")";
}

Debug& operator<<(Debug& debug, const DebugLayerSources value) {
    /* All those are a superset of Nodes, so if at least two are present, print
       them separately as printing the regular way one would result in
       `Ui::DebugLayerSource::NodeHierarchy|Ui::DebugLayerSource::NodeData|Ui::DebugLayerSource::Animators|Ui::DebugLayerSource(0x40)`
       and similar in the output. If more than two are present, it'll remove
       them recursively one by one. */
    {
        DebugLayerSource exclude{};
        UnsignedInt count = 0;
        /* As the last matching one is taken, the list is in reverse order
           compared to the enum */
        for(DebugLayerSource i: {DebugLayerSource::NodeAnimations,
                                 DebugLayerSource::NodeAnimationDetails,
                                 DebugLayerSource::NodeLayouts,
                                 DebugLayerSource::NodeLayoutDetails,
                                 DebugLayerSource::NodeData,
                                 DebugLayerSource::NodeDataDetails,
                                 DebugLayerSource::NodeHierarchy,
                                 DebugLayerSource::NodeOffsetSize}) {
            if(value >= i) {
                /* Only increase the count if the value is not a superset of
                   the previously remembered. Casting to DebugLayerSources as
                   otherwise >= isn't checking for a superset but for an
                   integer value. */
                if(exclude == DebugLayerSource{} || !(i >= DebugLayerSources{exclude}))
                    ++count;
                exclude = i;
            }
        }

        if(count >= 2) {
            return debug << exclude << Debug::nospace << "|" << Debug::nospace << ((value & ~exclude)|DebugLayerSource::Nodes);
        }
    }

    return Containers::enumSetDebugOutput(debug, value, "Ui::DebugLayerSources{}", {
        DebugLayerSource::NodeOffsetSize,
        DebugLayerSource::NodeHierarchy,
        DebugLayerSource::NodeDataDetails,
        /* Implied by NodeDataDetails, has to be after */
        DebugLayerSource::NodeData,
        DebugLayerSource::NodeLayoutDetails,
        /* Implied by NodeLayoutDetails, has to be after */
        DebugLayerSource::NodeLayouts,
        DebugLayerSource::NodeAnimationDetails,
        /* Implied by NodeAnimationDetails, has to be after */
        DebugLayerSource::NodeAnimations,
        /* Implied by NodeOffsetSize, NodeHierarchy, NodeData, NodeLayouts and
           NodeAnimations, has to be after */
        DebugLayerSource::Nodes,
        /* Implied by NodeData, has to be after */
        DebugLayerSource::Layers,
        /* Implied by NodeLayouts, has to be after */
        DebugLayerSource::Layouters,
        /* Implied by NodeAnimations, has to be after */
        DebugLayerSource::Animators,
    });
}

Debug& operator<<(Debug& debug, const DebugLayerFlag value) {
    debug << "Ui::DebugLayerFlag" << Debug::nospace;

    switch(value) {
        /* LCOV_EXCL_START */
        #define _c(value) case DebugLayerFlag::value: return debug << "::" #value;
        _c(NodeInspect)
        _c(NodeInspectSkipNoData)
        _c(ColorOff)
        _c(ColorAlways)
        #undef _c
        /* LCOV_EXCL_STOP */
    }

    return debug << "(" << Debug::nospace << Debug::hex << UnsignedByte(value) << Debug::nospace << ")";
}

Debug& operator<<(Debug& debug, const DebugLayerFlags value) {
    return Containers::enumSetDebugOutput(debug, value, "Ui::DebugLayerFlags{}", {
        DebugLayerFlag::NodeInspectSkipNoData,
        /* Implied by NodeInspectSkipNoData, has to be after */
        DebugLayerFlag::NodeInspect,
        DebugLayerFlag::ColorOff,
        DebugLayerFlag::ColorAlways,
    });
}

namespace {

constexpr Color3ub DefaultNodeHighlightColorMap[]{0x00ffff_rgb};

}

DebugLayer::State::State(const DebugLayerSources sources, const DebugLayerFlags flags): sources{sources}, flags{flags}, nodeHighlightColorMap{DefaultNodeHighlightColorMap} {
    /* Same checks are in setFlags(), make sure to keep them in sync, including
       tests */
    CORRADE_ASSERT(!(flags >= DebugLayerFlag::NodeInspect) || sources >= DebugLayerSource::Nodes,
        "Ui::DebugLayer:" << DebugLayerSource::Nodes << "has to be enabled for" << DebugLayerFlag::NodeInspect, );
    CORRADE_ASSERT(!(flags >= DebugLayerFlag::NodeInspectSkipNoData) || sources >= DebugLayerSource::NodeData,
        "Ui::DebugLayer:" << DebugLayerSource::NodeData << "has to be enabled for" << DebugLayerFlag::NodeInspectSkipNoData, );
}

/** @todo could also not allocate any state if no flags are set, to make it
    more efficient to have the debug layer created always and use it only if
    needed but the testing effort for all getters and setters is likely not
    worth it */
DebugLayer::DebugLayer(const LayerHandle handle, const DebugLayerSources sources, const DebugLayerFlags flags): DebugLayer{handle, Containers::pointer<State>(sources, flags)} {}

DebugLayer::DebugLayer(const LayerHandle handle, Containers::Pointer<State>&& state_): AbstractLayer{handle}, _state{Utility::move(state_)} {
    /* If we have node data attachments enabled, set the default name for this
       layer, and remember its handle so we know it's for this one. The
       allocation would get made in the next doPreUpdate() anyway so it's fine
       to do it here already, and assuming the debug layer is always added
       last it'll be already in its final size, without getting subsequently reallocated. */
    State& state = *_state;
    if(state.sources >= DebugLayerSource::Layers) {
        const UnsignedInt layerId = layerHandleId(handle);
        arrayResize(state.layers, layerId + 1);
        state.layers[layerId].handle = handle;
        state.layers[layerId].name = Containers::String::nullTerminatedGlobalView("Debug"_s);
    }
}

DebugLayer::DebugLayer(DebugLayer&&) noexcept = default;

DebugLayer::~DebugLayer() = default;

DebugLayer& DebugLayer::operator=(DebugLayer&&) noexcept = default;

DebugLayerSources DebugLayer::sources() const { return _state->sources; }

DebugLayerFlags DebugLayer::flags() const { return _state->flags; }

DebugLayer& DebugLayer::setFlags(const DebugLayerFlags flags) {
    State& state = *_state;
    /* Same checks are in the State constructor, make sure to keep them in
       sync, including tests */
    CORRADE_ASSERT(!(flags >= DebugLayerFlag::NodeInspect) || state.sources >= DebugLayerSource::Nodes,
        "Ui::DebugLayer::setFlags():" << DebugLayerSource::Nodes << "has to be enabled for" << DebugLayerFlag::NodeInspect, *this);
    CORRADE_ASSERT(!(flags >= DebugLayerFlag::NodeInspectSkipNoData) || state.sources >= DebugLayerSource::NodeData,
        "Ui::DebugLayer::setFlags():" << DebugLayerSource::NodeData << "has to be enabled for" << DebugLayerFlag::NodeInspectSkipNoData, *this);

    /* If a node is inspected and NodeInspect was cleared from flags, remove
       the highlight */
    if(state.currentInspectedNode != NodeHandle::Null && (state.flags & DebugLayerFlag::NodeInspect) && !(flags & DebugLayerFlag::NodeInspect)) {
        state.currentInspectedNode = NodeHandle::Null;

        /* If an inspect callback is set up, call it with an empty string to
           signal that the highlight is removed */
        if(state.nodeInspectCallback)
            state.nodeInspectCallback({});

        /* If we're drawing the highlight, trigger an update to remove the
           highlight from the draw data */
        if(doFeatures() >= LayerFeature::Draw)
            setNeedsUpdate(LayerState::NeedsDataUpdate);
    }

    state.flags = flags;

    return *this;
}

DebugLayer& DebugLayer::addFlags(const DebugLayerFlags flags) {
    return setFlags(_state->flags|flags);
}

DebugLayer& DebugLayer::clearFlags(const DebugLayerFlags flags) {
    return setFlags(_state->flags & ~flags);
}

DebugLayer& DebugLayer::setFlags(const DebugLayerFlags flags, const bool enabled) {
    return setFlags(enabled ?
        _state->flags | flags :
        _state->flags & ~flags);
}

Containers::StringView DebugLayer::nodeName(const NodeHandle handle) const {
    /* If we're not part of a UI, there's no way to track nodes and so all
       nodes would be left at an empty name. Consider that an error. */
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::nodeName(): layer not part of a user interface", {});
    /* Handles with zero generation are never valid, and their bit pattern
       might get internally abused to store other information, so disallow
       them. OTOH I feel this isn't important to mention in nodeName() docs, as
       it's a low-level property most users don't need to be aware of. This
       check is also a superset of a check for NodeHandle::Null, which is not
       allowed either. */
    CORRADE_ASSERT(nodeHandleGeneration(handle),
        "Ui::DebugLayer::nodeName(): invalid handle" << handle, {});
    const State& state = *_state;
    /* If the feature isn't enabled, do nothing */
    if(!(state.sources >= DebugLayerSource::Nodes))
        return {};

    const UnsignedInt nodeId = nodeHandleId(handle);
    if(nodeId < state.nodes.size() && state.nodes[nodeId].handle == handle)
        return state.nodes[nodeId].name;
    return {};
}

DebugLayer& DebugLayer::setNodeName(const NodeHandle handle, Containers::StringView name) {
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::setNodeName(): layer not part of a user interface", *this);
    /* Handles with zero generation are never valid, and their bit pattern
       might get internally abused to store other information, so disallow
       them. OTOH I feel this isn't important to mention in setNodeName() docs,
       as it's a low-level property most users don't need to be aware of. This
       check is also a superset of a check for NodeHandle::Null, which is not
       allowed either. */
    CORRADE_ASSERT(nodeHandleGeneration(handle),
        "Ui::DebugLayer::setNodeName(): invalid handle" << handle, *this);
    State& state = *_state;
    /* If the feature isn't enabled, do nothing */
    if(!(state.sources >= DebugLayerSource::Nodes))
        return *this;

    const UnsignedInt nodeId = nodeHandleId(handle);
    if(state.nodes.size() <= nodeId) {
        /** @todo ugh, this is duplicated between here and doPreUpdate(), unify
            somehow */
        CORRADE_INTERNAL_ASSERT(state.currentHighlightedNodes.size() == state.nodes.size());
        arrayResize(state.nodes, ValueInit, nodeId + 1);
        arrayResize(state.nodesToHighlightStorage, ValueInit, (nodeId + 8)/8);
        state.currentHighlightedNodes = Containers::MutableBitArrayView{state.nodesToHighlightStorage.data(), 0, nodeId + 1};
    }

    Implementation::DebugLayerNode& node = state.nodes[nodeId];
    node.handle = handle;
    node.name = Containers::String::nullTerminatedGlobalView(name);

    return *this;
}

Containers::StringView DebugLayer::layerName(const LayerHandle handle) const {
    /* If we're not part of a UI, there's no way to track layers and so all
       layers would be left at an empty name. Consider that an error. */
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::layerName(): debug layer not part of a user interface", {});
    /* Handles with zero generation are never valid, and their bit pattern
       might get internally abused to store other information, so disallow
       them. OTOH I feel this isn't important to mention in layerName() docs,
       as it's a low-level property most users don't need to be aware of. This
       check is also a superset of a check for LayerHandle::Null, which is not
       allowed either. */
    CORRADE_ASSERT(layerHandleGeneration(handle),
        "Ui::DebugLayer::layerName(): invalid handle" << handle, {});
    const State& state = *_state;
    /* If the feature isn't enabled, do nothing */
    if(!(state.sources >= DebugLayerSource::Layers))
        return {};

    const UnsignedInt layerId = layerHandleId(handle);
    if(layerId < state.layers.size() && state.layers[layerId].handle == handle)
        return state.layers[layerId].name;
    return {};
}

DebugLayer& DebugLayer::setLayerName(const AbstractLayer& instance, const Containers::StringView name) {
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::setLayerName(): debug layer not part of a user interface", *this);
    CORRADE_ASSERT(ui().isHandleValid(instance.handle()) && &ui().layer(instance.handle()) == &instance,
        "Ui::DebugLayer::setLayerName(): layer not part of the same user interface", *this);
    State& state = *_state;
    /* If the feature isn't enabled, do nothing */
    if(!(state.sources >= DebugLayerSource::Layers))
        return *this;

    /* If there are not enough tracked layers, add. Otherwise replace the
       instance to correctly free any existing debug integration. */
    const UnsignedInt layerId = layerHandleId(instance.handle());
    if(state.layers.size() <= layerId)
        arrayResize(state.layers, ValueInit, layerId + 1);
    else
        state.layers[layerId] = Implementation::DebugLayerLayer{};

    Implementation::DebugLayerLayer& layer = state.layers[layerId];
    layer.handle = instance.handle();
    layer.name = Containers::String::nullTerminatedGlobalView(name);

    return *this;
}

void** DebugLayer::setLayerNameDebugIntegration(const AbstractLayer& instance, const Containers::StringView& name, void(*const deleter)(void*), void(*const print)(void*, Debug&, const AbstractLayer&, const Containers::StringView&, LayerDataHandle)) {
    /* This already enlarges _state->layers and frees previous integration
       instance if there's any, no need to do that here again. Well, unless it
       asserted, in which case bail. */
    setLayerName(instance, name);
    const UnsignedInt layerId = layerHandleId(instance.handle());
    State& state = *_state;
    #ifdef CORRADE_GRACEFUL_ASSERT
    if(layerId >= state.layers.size())
        return {};
    #endif

    Implementation::DebugLayerLayer& layer = state.layers[layerId];
    CORRADE_INTERNAL_DEBUG_ASSERT(!layer.integration && !layer.deleter && !layer.print);

    /* Save the integration only if node data details are wanted (as for
       example one might not want such amount of verbosity). If not, return
       null so the instance doesn't get allocated at all. */
    if(state.sources >= DebugLayerSource::NodeDataDetails) {
        layer.deleter = deleter;
        layer.print = print;
        return &layer.integration;
    } else return nullptr;
}

Containers::StringView DebugLayer::animatorName(const AnimatorHandle handle) const {
    /* If we're not part of a UI, there's no way to track animators and so all
       animators would be left at an empty name. Consider that an error. */
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::animatorName(): debug layer not part of a user interface", {});
    /* Handles with zero generation are never valid, and their bit pattern
       might get internally abused to store other information, so disallow
       them. OTOH I feel this isn't important to mention in animatorName()
       docs, as it's a low-level property most users don't need to be aware of.
       This check is also a superset of a check for AnimatorHandle::Null, which
       is not allowed either. */
    CORRADE_ASSERT(animatorHandleGeneration(handle),
        "Ui::DebugLayer::animatorName(): invalid handle" << handle, {});
    const State& state = *_state;
    /* If the feature isn't enabled, do nothing */
    if(!(state.sources >= DebugLayerSource::Animators))
        return {};

    const UnsignedInt animatorId = animatorHandleId(handle);
    if(animatorId < state.animators.size() && state.animators[animatorId].handle == handle)
        return state.animators[animatorId].name;
    return {};
}

DebugLayer& DebugLayer::setAnimatorName(const AbstractAnimator& instance, const Containers::StringView name) {
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::setAnimatorName(): debug layer not part of a user interface", *this);
    CORRADE_ASSERT(ui().isHandleValid(instance.handle()) && &ui().animator(instance.handle()) == &instance,
        "Ui::DebugLayer::setAnimatorName(): animator not part of the same user interface", *this);
    State& state = *_state;
    /* If the feature isn't enabled, do nothing */
    if(!(state.sources >= DebugLayerSource::Animators))
        return *this;

    /* If there are not enough tracked layers, add. Otherwise replace the
       instance to correctly free any existing debug integration. */
    const UnsignedInt animatorId = animatorHandleId(instance.handle());
    if(state.animators.size() <= animatorId)
        arrayResize(state.animators, ValueInit, animatorId + 1);
    else
        state.animators[animatorId] = Implementation::DebugLayerAnimator{};

    Implementation::DebugLayerAnimator& animator = state.animators[animatorId];
    animator.handle = instance.handle();
    animator.name = Containers::String::nullTerminatedGlobalView(name);

    return *this;
}

void** DebugLayer::setAnimatorNameDebugIntegration(const AbstractAnimator& instance, const Containers::StringView& name, void(*const deleter)(void*), void(*const print)(void*, Debug&, const AbstractAnimator&, const Containers::StringView&, AnimatorDataHandle)) {
    /* This already enlarges _state->animators and frees previous integration
       instance if there's any, no need to do that here again. Well, unless it
       asserted, in which case bail. */
    setAnimatorName(instance, name);
    const UnsignedInt animatorId = animatorHandleId(instance.handle());
    State& state = *_state;
    #ifdef CORRADE_GRACEFUL_ASSERT
    if(animatorId >= state.animators.size())
        return {};
    #endif

    Implementation::DebugLayerAnimator& animator = state.animators[animatorId];
    CORRADE_INTERNAL_DEBUG_ASSERT(!animator.integration && !animator.deleter && !animator.print);

    /* Save the integration only if node animation details are wanted (as for
       example one might not want such amount of verbosity). If not, return
       null so the instance doesn't get allocated at all. */
    if(state.sources >= DebugLayerSource::NodeAnimationDetails) {
        animator.deleter = deleter;
        animator.print = print;
        return &animator.integration;
    } else return nullptr;
}

Containers::StringView DebugLayer::layouterName(const LayouterHandle handle) const {
    /* If we're not part of a UI, there's no way to track layouters and so all
       layouters would be left at an empty name. Consider that an error. */
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::layouterName(): debug layer not part of a user interface", {});
    /* Handles with zero generation are never valid, and their bit pattern
       might get internally abused to store other information, so disallow
       them. OTOH I feel this isn't important to mention in layouterName()
       docs, as it's a low-level property most users don't need to be aware of.
       This check is also a superset of a check for LayouterHandle::Null, which
       is not allowed either. */
    CORRADE_ASSERT(layouterHandleGeneration(handle),
        "Ui::DebugLayer::layouterName(): invalid handle" << handle, {});
    const State& state = *_state;
    /* If the feature isn't enabled, do nothing */
    if(!(state.sources >= DebugLayerSource::Layouters))
        return {};

    const UnsignedInt layouterId = layouterHandleId(handle);
    if(layouterId < state.layouters.size() && state.layouters[layouterId].handle == handle)
        return state.layouters[layouterId].name;
    return {};
}

DebugLayer& DebugLayer::setLayouterName(const AbstractLayouter& instance, const Containers::StringView name) {
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::setLayouterName(): debug layer not part of a user interface", *this);
    CORRADE_ASSERT(ui().isHandleValid(instance.handle()) && &ui().layouter(instance.handle()) == &instance,
        "Ui::DebugLayer::setLayouterName(): layouter not part of the same user interface", *this);
    State& state = *_state;
    /* If the feature isn't enabled, do nothing */
    if(!(state.sources >= DebugLayerSource::Layouters))
        return *this;

    /* If there are not enough tracked layers, add. Otherwise replace the
       instance to correctly free any existing debug integration. */
    const UnsignedInt layouterId = layouterHandleId(instance.handle());
    if(state.layouters.size() <= layouterId)
        arrayResize(state.layouters, ValueInit, layouterId + 1);
    else
        state.layouters[layouterId] = Implementation::DebugLayerLayouter{};

    Implementation::DebugLayerLayouter& layouter = state.layouters[layouterId];
    layouter.handle = instance.handle();
    layouter.name = Containers::String::nullTerminatedGlobalView(name);

    return *this;
}

void** DebugLayer::setLayouterNameDebugIntegration(const AbstractLayouter& instance, const Containers::StringView& name, void(*const deleter)(void*), void(*const print)(void*, Debug&, const AbstractLayouter&, const Containers::StringView&, LayouterDataHandle)) {
    /* This already enlarges _state->layouters and frees previous integration
       instance if there's any, no need to do that here again. Well, unless it
       asserted, in which case bail. */
    setLayouterName(instance, name);
    const UnsignedInt layouterId = layouterHandleId(instance.handle());
    State& state = *_state;
    #ifdef CORRADE_GRACEFUL_ASSERT
    if(layouterId >= state.layouters.size())
        return {};
    #endif

    Implementation::DebugLayerLayouter& layouter = state.layouters[layouterId];
    CORRADE_INTERNAL_DEBUG_ASSERT(!layouter.integration && !layouter.deleter && !layouter.print);

    /* Save the integration only if node layout details are wanted (as for
       example one might not want such amount of verbosity). If not, return
       null so the instance doesn't get allocated at all. */
    if(state.sources >= DebugLayerSource::NodeLayoutDetails) {
        layouter.deleter = deleter;
        layouter.print = print;
        return &layouter.integration;
    } else return nullptr;
}

Color4 DebugLayer::nodeInspectColor() const {
    return _state->nodeInspectColor;
}

DebugLayer& DebugLayer::setNodeInspectColor(const Color4& color) {
    _state->nodeInspectColor = color;

    /* If this is a subclass that draws, trigger an update so the highlight
       rectangle is shown or hidden as appropriate */
    if(doFeatures() >= LayerFeature::Draw)
        setNeedsUpdate(LayerState::NeedsDataUpdate);

    return *this;
}

Containers::Pair<Pointers, Modifiers> DebugLayer::nodeInspectGesture() const {
    return {_state->nodeInspectPointers, _state->nodeInspectModifiers};
}

DebugLayer& DebugLayer::setNodeInspectGesture(const Pointers pointers, const Modifiers modifiers) {
    CORRADE_ASSERT(pointers,
        "Ui::DebugLayer::setNodeInspectGesture(): expected at least one pointer", *this);
    _state->nodeInspectPointers = pointers;
    _state->nodeInspectModifiers = modifiers;
    return *this;
}

bool DebugLayer::hasNodeInspectCallback() const {
    return !!_state->nodeInspectCallback;
}

DebugLayer& DebugLayer::setNodeInspectCallback(Containers::Function<void(Containers::StringView)>&& callback) {
    _state->nodeInspectCallback = Utility::move(callback);
    return *this;
}

NodeHandle DebugLayer::currentInspectedNode() const {
    const State& state = *_state;
    CORRADE_ASSERT(state.flags >= DebugLayerFlag::NodeInspect,
        "Ui::DebugLayer::currentInspectedNode():" << DebugLayerFlag::NodeInspect << "not enabled", {});
    return state.currentInspectedNode;
}

bool DebugLayer::inspectNode(const NodeHandle handle) {
    /* Handles with zero generation are never valid, and their bit pattern
       might get internally abused to store other information, so disallow
       them. OTOH I feel this isn't important to mention in inspectNode() docs,
       as it's a low-level property most users don't need to be aware of.

       This is only done here and not in inspectNodeInternal(), that function
       is only called from an event handler which should get the node handle
       correct. */
    CORRADE_ASSERT(handle == NodeHandle::Null || nodeHandleGeneration(handle),
        "Ui::DebugLayer::inspectNode(): invalid handle" << handle, {});
    return inspectNodeInternal(handle, {});
}

/* Is called from doPointerPressEvent() with
   DebugLayerFlag::NodeInspectSkipNoData optionally set to allow skipping empty
   nodes from a UI interaction but not from a programmatic inspectNode()
   call */
bool DebugLayer::inspectNodeInternal(const NodeHandle handle, const DebugLayerFlags flags) {
    State& state = *_state;
    CORRADE_ASSERT(state.flags >= DebugLayerFlag::NodeInspect,
        "Ui::DebugLayer::inspectNode():" << DebugLayerFlag::NodeInspect << "not enabled", {});
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::inspectNode(): layer not part of a user interface", {});
    const AbstractUserInterface& ui = this->ui();

    /* If the handle is null or unknown, reset the currently inspected node and
       call the callback with an empty string. Return true only for null, false
       indicates unknown node. */
    if(handle == NodeHandle::Null || nodeHandleId(handle) >= state.nodes.size() || state.nodes[nodeHandleId(handle)].handle != handle) {
        /* This can only happen when called from inspectNode(), not from
           doPointerPressEvent(), as there update() is called before and the
           handle is always valid. In other words, that function can assume
           `false` is returned only if NodeInspectSkipNoData is set and given
           node is indeed empty. */
        CORRADE_INTERNAL_ASSERT(!flags);

        if(state.currentInspectedNode != NodeHandle::Null) {
            state.currentInspectedNode = NodeHandle::Null;
            if(state.nodeInspectCallback)
                state.nodeInspectCallback({});
            /* If this is a subclass that draws, trigger an update so the
               highlight rectangle is hidden as appropriate */
            if(doFeatures() >= LayerFeature::Draw)
                setNeedsUpdate(LayerState::NeedsDataUpdate);
        }
        return handle == NodeHandle::Null;
    }

    /* Collect all data, layout and animation assignments before any printing
       to know whether there are any at all */
    Containers::Array<DataHandle> data;
    Containers::Array<LayoutHandle> layouts;
    Containers::Array<AnimationHandle> animations;
    if(state.sources >= DebugLayerSource::NodeData) for(LayerHandle layerHandle = ui.layerFirst(); layerHandle != LayerHandle::Null; layerHandle = ui.layerNext(layerHandle)) {
        /* Skip the debug layer itself, layers that have no instance and layers
           we don't know about yet (if inspectNode() is called, there may be
           layers that are yet unknown to the DebugLayer, either ones with IDs
           outside of the state.layers bounds or ones that got removed and the
           slot reused for others). Since we're iterating over UI's own layer
           order the handles should be all valid. */
        CORRADE_INTERNAL_DEBUG_ASSERT(ui.isHandleValid(layerHandle));
        const UnsignedInt layerId = layerHandleId(layerHandle);
        if(layerHandle == this->handle() ||
           !ui.hasLayerInstance(layerHandle) ||
           layerId >= state.layers.size() ||
           state.layers[layerId].handle != layerHandle)
            continue;

        const AbstractLayer& layer = ui.layer(layerHandle);
        const UnsignedInt dataCapacity = layer.capacity();
        const Containers::StridedArrayView1D<const UnsignedShort> dataGenerations = layer.generations();
        for(UnsignedInt dataId = 0; dataId != dataCapacity; ++dataId) {
            const LayerDataHandle dataHandle = layerDataHandle(dataId, dataGenerations[dataId]);
            if(layer.isHandleValid(dataHandle) && layer.node(dataHandle) == handle)
                arrayAppend(data, Ui::dataHandle(layerHandle, dataHandle));
        }
    }
    if(state.sources >= DebugLayerSource::NodeLayouts) for(LayouterHandle layouterHandle = ui.layouterFirst(); layouterHandle != LayouterHandle::Null; layouterHandle = ui.layouterNext(layouterHandle)) {
        /* Skip layouters that have no instance and layouters we don't know
           about yet (if inspectNode() is called, there may be layouters that
           are yet unknown to the DebugLayer, either ones with IDs outside of
           the state.layouters bounds or ones that got removed and the slot
           reused for others). Since we're iterating over UI's own layouter
           order the handles should be all valid. */
        CORRADE_INTERNAL_DEBUG_ASSERT(ui.isHandleValid(layouterHandle));
        const UnsignedInt layouterId = layouterHandleId(layouterHandle);
        if(!ui.hasLayouterInstance(layouterHandle) ||
           layouterId >= state.layouters.size() ||
           state.layouters[layouterId].handle != layouterHandle)
            continue;

        const AbstractLayouter& layouter = ui.layouter(layouterHandle);
        const UnsignedInt dataCapacity = layouter.capacity();
        const Containers::StridedArrayView1D<const UnsignedShort> dataGenerations = layouter.generations();
        for(UnsignedInt dataId = 0; dataId != dataCapacity; ++dataId) {
            const LayouterDataHandle dataHandle = layouterDataHandle(dataId, dataGenerations[dataId]);
            if(layouter.isHandleValid(dataHandle) && layouter.node(dataHandle) == handle)
                arrayAppend(layouts, layoutHandle(layouterHandle, dataHandle));
        }
    }
    if(state.sources >= DebugLayerSource::NodeAnimations) for(UnsignedInt animatorId = 0; animatorId != state.animators.size(); ++animatorId) {
        /* Skip animators that are freed or that we don't know about yet (if
           inspectNode() is called, there may be animators that are yet unknown
           to the DebugLayer, either ones with IDs outside of the
           state.animators bounds or ones that got removed and the slot reused
           for others), and animators that have no instance */
        const Implementation::DebugLayerAnimator& animator = state.animators[animatorId];
        if(!ui.isHandleValid(animator.handle) ||
            !ui.hasAnimatorInstance(animator.handle))
            continue;

        /* Query only animators that support node attachment */
        /** @todo support also animations attached to data, basically for each
            layer that has some data in given node it should go through
            animators attached to that layer and check which animations are
            attached to those */
        const AbstractAnimator& animatorInstance = ui.animator(animator.handle);
        if(!(animatorInstance.features() >= AnimatorFeature::NodeAttachment))
            continue;

        const AnimatorHandle animatorHandle = animatorInstance.handle();
        const UnsignedInt dataCapacity = animatorInstance.capacity();
        const Containers::StridedArrayView1D<const UnsignedShort> dataGenerations = animatorInstance.generations();
        for(UnsignedInt dataId = 0; dataId != dataCapacity; ++dataId) {
            const AnimatorDataHandle dataHandle = animatorDataHandle(dataId, dataGenerations[dataId]);
            if(animatorInstance.isHandleValid(dataHandle) && animatorInstance.node(dataHandle) == handle)
                arrayAppend(animations, animationHandle(animatorHandle, dataHandle));
        }
    }

    /* If we're instructed to skip empty nodes and there are no data, layout or
       animation attachments, exit. This can only happen when called from
       doPointerPressEvent(), when called from inspectNode() the `flags` are
       always empty. */
    /** @todo might eventually be useful to do this also if there are data but
        none of them are from a visual or event handling layer? */
    if(flags >= DebugLayerFlag::NodeInspectSkipNoData && data.isEmpty()) {
        /* The data array is empty also if NodeData isn't enabled, but the
           constructor and setFlags() should have checked that NodeData is set
           for NodeInspectSkipNoData to be enabled. */
        CORRADE_INTERNAL_ASSERT(state.sources >= DebugLayerSource::NodeData);
        return false;
    }

    /* Scope the (optional) output redirection to prevent it from being active
       even during the callback at the end, which could cause strange memory
       corruption issues if the callback attempts to print to Debug as well */
    Containers::String out;
    {
        /* Disable colors if:
            - ColorOff is set, which has the precedence over everything else
            - ColorAlways isn't set, and
                - Either we have a callback output (which obv. isn't a TTY)
                - Or we have an output that isn't a TTY */
        const Debug::Flags disableColors =
            state.flags >= DebugLayerFlag::ColorOff || (!(state.flags >= DebugLayerFlag::ColorAlways) && (state.nodeInspectCallback || !Debug::isTty())) ?
                Debug::Flag::DisableColors : Debug::Flags{};
        Debug debug = state.nodeInspectCallback ?
            Debug{&out, Debug::Flag::NoNewlineAtTheEnd|disableColors} :
            Debug{Debug::Flag::NoNewlineAtTheEnd|disableColors};
        const Implementation::DebugLayerNode& node = state.nodes[nodeHandleId(handle)];
        CORRADE_INTERNAL_ASSERT(node.handle == handle);
        debug << Debug::boldColor(Debug::Color::Default) << (ui.isNodeTopLevel(handle) ? "Top-level node" : "Node") << Debug::resetColor << Debug::packed << handle;
        /* `magnum-sceneconverter --info` etc. print a `:` after resource ID
           and before name, but here it'd be ideally without a `:` if neither
           node hierarchy nor any attachments exist, and the logic for that
           would be too complex and annoying to test. Moreover, the packed
           handle printing is already specific enough to not be mistakenly
           treated as part of the name, so not having a `:` should be fine. */
        if(node.name)
            debug << Debug::boldColor(Debug::Color::Yellow) << node.name << Debug::resetColor;
        debug << Debug::newline;

        if(state.sources >= DebugLayerSource::NodeOffsetSize) {
            debug << "  Offset:" << Debug::packed << ui.nodeOffset(handle) << Debug::nospace << ", size:" << Debug::packed << ui.nodeSize(handle) << Debug::newline;
        }

        if(const NodeFlags nodeFlags = ui.nodeFlags(handle))
            debug << "  Flags:" << Debug::color(Debug::Color::Cyan) << Debug::packed << nodeFlags << Debug::resetColor << Debug::newline;

        if(state.sources >= DebugLayerSource::NodeHierarchy) {
            /* Calculate hierarchy depth */
            UnsignedInt depth = 0;
            {
                NodeHandle parent = ui.nodeParent(handle);
                while(parent != NodeHandle::Null) {
                    parent = ui.nodeParent(parent);
                    ++depth;
                }
            }

            /* Calculate child count. Done by linearly going over all nodes and
               picking ones that have this node set as a parent. It's "fine" to
               do it like this for just one node total, but if children for
               more nodes will eventually get queried, then it's better to use
               the algorithms from AbstractUserInterface internals. */
            UnsignedInt childCount = 0;
            UnsignedInt hiddenChildCount = 0;
            UnsignedInt disabledChildCount = 0;
            UnsignedInt noEventChildCount = 0;
            for(const Implementation::DebugLayerNode& childNode: state.nodes) {
                /* Skip nodes that are null (i.e., free slots after removed
                   nodes), nodes that aren't valid (if inspectNode() is called,
                   there may be nodes that are already removed but DebugLayer
                   doesn't know about that yet), and nodes that aren't children
                   of this node */
                if(childNode.handle == NodeHandle::Null ||
                   !ui.isHandleValid(childNode.handle) ||
                   ui.nodeParent(childNode.handle) != handle)
                    continue;

                ++childCount;
                if(ui.nodeFlags(childNode.handle) >= Ui::NodeFlag::Hidden)
                    ++hiddenChildCount;
                else if(ui.nodeFlags(childNode.handle) >= Ui::NodeFlag::Disabled)
                    ++disabledChildCount;
                else if(ui.nodeFlags(childNode.handle) >= Ui::NodeFlag::NoEvents)
                    ++noEventChildCount;
            }

            if(depth == 0)
                debug << "  Root node";
            else
                debug << "  Nested at level" << depth;
            debug << "with" << childCount << "direct children" << Debug::newline;
            if(hiddenChildCount)
                debug << "    of which" << hiddenChildCount << Debug::color(Debug::Color::Cyan) << Debug::packed << NodeFlag::Hidden << Debug::resetColor << Debug::newline;
            if(disabledChildCount)
                debug << "    of which" << disabledChildCount << Debug::color(Debug::Color::Cyan) << Debug::packed << NodeFlag::Disabled << Debug::resetColor << Debug::newline;
            if(noEventChildCount)
                debug << "    of which" << noEventChildCount << Debug::color(Debug::Color::Cyan) << Debug::packed << NodeFlag::NoEvents << Debug::resetColor << Debug::newline;
        }

        /* Layer data. If DebugLayerSource::NodeData isn't enabled, the `data`
           array wasn't filled above so this is a no-op. */
        {
            UnsignedInt otherLayerCount = 0;
            UnsignedInt otherDataCount = 0;
            bool hasNamedLayers = false;

            LayerHandle layerHandle = LayerHandle::Null;
            const Implementation::DebugLayerLayer* layer = nullptr;
            const AbstractLayer* layerInstance = nullptr;
            bool hasOtherDataFromThisLayer = false;
            UnsignedInt namedLayerDataCount = 0;
            for(std::size_t i = 0; i != data.size(); ) {
                /* New layer, fetch its data and reset counters */
                const DataHandle dataHandle = data[i];
                if(dataHandleLayer(dataHandle) != layerHandle) {
                    layerHandle = dataHandleLayer(dataHandle);
                    layer = &state.layers[layerHandleId(layerHandle)];
                    layerInstance = &ui.layer(layerHandle);
                    hasOtherDataFromThisLayer = false;
                    namedLayerDataCount = 0;
                }

                /* Print detailed data properties or increment their counter */
                if(layer->print) {
                    hasNamedLayers = true;
                    layer->print(layer->integration, debug, *layerInstance, layer->name, dataHandleData(dataHandle));
                } else if(layer->name) {
                    hasNamedLayers = true;
                    ++namedLayerDataCount;
                } else {
                    hasOtherDataFromThisLayer = true;
                    ++otherDataCount;
                }

                /* Increment for the next iteration. If layer of the next data
                   is different from the current or we're at the end, print
                   summary for the current one */
                ++i;
                if(i == data.size() || dataHandleLayer(data[i]) != layerHandle) {
                    if(namedLayerDataCount) {
                        debug << " " << namedLayerDataCount << "data from layer" << Debug::packed << layerHandle << Debug::color(Debug::Color::Yellow) << layer->name << Debug::resetColor << Debug::newline;
                    }

                    if(hasOtherDataFromThisLayer)
                        ++otherLayerCount;
                }
            }

            if(otherDataCount)
                debug << " " << otherDataCount << "data from" << otherLayerCount << (hasNamedLayers ? "other layers" : "layers") << Debug::newline;
            else CORRADE_INTERNAL_ASSERT(otherLayerCount == 0);

        /* Layouts. If DebugLayerSource::NodeLayouts isn't enabled, the
           `layouts` array wasn't filled above so this is a no-op. */
        } {
            UnsignedInt otherLayouterCount = 0;
            UnsignedInt otherLayoutCount = 0;
            bool hasNamedLayouters = false;

            LayouterHandle layouterHandle = LayouterHandle::Null;
            const Implementation::DebugLayerLayouter* layouter = nullptr;
            const AbstractLayouter* layouterInstance = nullptr;
            bool hasOtherLayoutsFromThisLayouter = false;
            UnsignedInt namedLayouterDataCount = 0;
            for(std::size_t i = 0; i != layouts.size(); ) {
                /* New layouter, fetch its data and reset counters */
                const LayoutHandle layoutHandle = layouts[i];
                if(layoutHandleLayouter(layoutHandle) != layouterHandle) {
                    layouterHandle = layoutHandleLayouter(layoutHandle);
                    layouter = &state.layouters[layouterHandleId(layouterHandle)];
                    layouterInstance = &ui.layouter(layouterHandle);
                    hasOtherLayoutsFromThisLayouter = false;
                    namedLayouterDataCount = 0;
                }

                /* Print detailed data properties or increment their counter */
                if(layouter->print) {
                    hasNamedLayouters = true;
                    layouter->print(layouter->integration, debug, *layouterInstance, layouter->name, layoutHandleData(layoutHandle));
                } else if(layouter->name) {
                    hasNamedLayouters = true;
                    ++namedLayouterDataCount;
                } else {
                    hasOtherLayoutsFromThisLayouter = true;
                    ++otherLayoutCount;
                }

                /* Increment for the next iteration. If layouter of the next
                   layout is different from the current or we're at the end,
                   print summary for the current one */
                ++i;
                if(i == layouts.size() || layoutHandleLayouter(layouts[i]) != layouterHandle) {
                    if(namedLayouterDataCount) {
                        debug << " " << namedLayouterDataCount << "layouts from layouter" << Debug::packed << layouterHandle << Debug::color(Debug::Color::Yellow) << layouter->name << Debug::resetColor << Debug::newline;
                    }

                    if(hasOtherLayoutsFromThisLayouter)
                        ++otherLayouterCount;
                }
            }

            if(otherLayoutCount)
                debug << " " << otherLayoutCount << "layouts from" << otherLayouterCount << (hasNamedLayouters ? "other layouters" : "layouters") << Debug::newline;
            else CORRADE_INTERNAL_ASSERT(otherLayouterCount == 0);

        /* Animations. If DebugLayerSource::NodeAnimations isn't enabled, the
           `animations` array wasn't filled above so this is a no-op. */
        } {
            /* Five entries, each for one AnimationState */
            constexpr UnsignedInt animationStateCount = 5;
            UnsignedInt otherAnimatorCount[animationStateCount]{};
            UnsignedInt otherAnimationCount[animationStateCount]{};
            bool hasNamedAnimators = false;

            AnimatorHandle animatorHandle = AnimatorHandle::Null;
            const Implementation::DebugLayerAnimator* animator = nullptr;
            const AbstractAnimator* animatorInstance = nullptr;
            /* Five entries, each for one AnimationState */
            bool hasOtherAnimationsFromThisAnimator[animationStateCount]{};
            UnsignedInt namedAnimatorDataCount[animationStateCount]{};
            for(std::size_t i = 0; i != animations.size(); ) {
                /* New animator, fetch its data and reset counters */
                const AnimationHandle animationHandle = animations[i];
                if(animationHandleAnimator(animationHandle) != animatorHandle) {
                    animatorHandle = animationHandleAnimator(animationHandle);
                    animator = &state.animators[animatorHandleId(animatorHandle)];
                    animatorInstance = &ui.animator(animatorHandle);
                    for(std::size_t j = 0; j != animationStateCount; ++j) {
                        hasOtherAnimationsFromThisAnimator[j] = false;
                        namedAnimatorDataCount[j] = 0;
                    }
                }

                /* Print detailed data properties or increment their counter */
                const UnsignedInt animationStateId = UnsignedInt(animatorInstance->state(animationHandle));
                CORRADE_INTERNAL_ASSERT(animationStateId < animationStateCount);
                if(animator->print) {
                    hasNamedAnimators = true;
                    animator->print(animator->integration, debug, *animatorInstance, animator->name, animationHandleData(animationHandle));
                } else if(animator->name) {
                    hasNamedAnimators = true;
                    ++namedAnimatorDataCount[animationStateId];
                } else {
                    hasOtherAnimationsFromThisAnimator[animationStateId] = true;
                    ++otherAnimationCount[animationStateId];
                }

                /* Increment for the next iteration. If animator of the next
                   animation is different from the current or we're at the end,
                   print summary for the current one */
                ++i;
                if(i == animations.size() || animationHandleAnimator(animations[i]) != animatorHandle) {
                    for(UnsignedInt j = 0; j != animationStateCount; ++j) {
                        if(namedAnimatorDataCount[j]) {
                            debug << " " << namedAnimatorDataCount[j] << Debug::color(Debug::Color::Cyan) << Debug::packed << AnimationState(j) << Debug::resetColor << "animations from animator" << Debug::packed << animator->handle << Debug::color(Debug::Color::Yellow) << animator->name << Debug::resetColor << Debug::newline;
                        }

                        if(hasOtherAnimationsFromThisAnimator[j])
                            ++otherAnimatorCount[j];
                    }
                }
            }

            for(UnsignedInt i = 0; i != animationStateCount; ++i) {
                if(otherAnimationCount[i])
                    debug << " " << otherAnimationCount[i] << Debug::color(Debug::Color::Cyan) << Debug::packed << AnimationState(i) << Debug::resetColor << "animations from" << otherAnimatorCount[i] << (hasNamedAnimators ? "other animators" : "animators") << Debug::newline;
                else CORRADE_INTERNAL_ASSERT(otherAnimatorCount[i] == 0);
            }
        }
    }

    if(state.currentInspectedNode != handle) {
        state.currentInspectedNode = handle;
        /* If this is a subclass that draws and the handle differs, trigger an
           update so the highlight rectangle is shown or hidden as
           appropriate */
        if(doFeatures() >= LayerFeature::Draw)
            setNeedsUpdate(LayerState::NeedsDataUpdate);
    }

    /* At this point the debug output redirection is no longer active so we can
       pass the result to the callback without the redirection being active
       even in the callback */
    if(state.nodeInspectCallback) {
        /* Be nice and make the output null-terminated and without the trailing
           newline. Ideally we wouldn't print the newline at all but it's hard
           to achieve, especially with externally supplied DebugIntegration
           instances.

           The assert is worded with assumption that there's a missing newline
           in third-party integrations, if it fires for Ui itself, tell me I'm
           stupid. */
        CORRADE_ASSERT(out.hasSuffix("\n"),
            "Ui::DebugLayer: expected DebugIntegration::print() to end with a newline but got" << out.suffix(out.findLast('\n').end()).trimmedPrefix(), {});
        out.back() = '\0';
        state.nodeInspectCallback({out.exceptSuffix("\0"_s), Containers::StringViewFlag::NullTerminated});
    }

    return true;
}

Containers::ArrayView<const Vector3ub> DebugLayer::nodeHighlightColorMap() const {
    return _state->nodeHighlightColorMap;
}

Float DebugLayer::nodeHighlightColorMapAlpha() const {
    return _state->nodeHighlightColorMapAlpha;
}

Float DebugLayer::nodeHighlightColorMapScale() const {
    return _state->nodeHighlightColorMapScale;
}

DebugLayer& DebugLayer::setNodeHighlightColorMap(const Containers::ArrayView<const Vector3ub> colormap, const Float alpha, const Float scale) {
    CORRADE_ASSERT(!colormap.isEmpty(),
        "Ui::DebugLayer::setNodeHighlightColorMap(): expected colormap to have at least one element", *this);

    State& state = *_state;
    state.nodeHighlightColorMap = colormap;
    state.nodeHighlightColorMapAlpha = alpha;
    state.nodeHighlightColorMapScale = scale;

    /* If this is a subclass that draws, trigger an update so the colors are
       recalculated */
    /** @todo do only if anything set, once any() exists on BitArrayView */
    if(doFeatures() >= LayerFeature::Draw)
        setNeedsUpdate(LayerState::NeedsDataUpdate);

    return *this;
}

Containers::Pair<Pointers, Modifiers> DebugLayer::nodeHighlightGesture() const {
    return {_state->nodeHighlightPointers, _state->nodeHighlightModifiers};
}

DebugLayer& DebugLayer::setNodeHighlightGesture(const Pointers pointers, const Modifiers modifiers) {
    CORRADE_ASSERT(pointers,
        "Ui::DebugLayer::setNodeHighlightGesture(): expected at least one pointer", *this);
    _state->nodeHighlightPointers = pointers;
    _state->nodeHighlightModifiers = modifiers;
    return *this;
}

Containers::BitArrayView DebugLayer::currentHighlightedNodes() const {
    const State& state = *_state;
    CORRADE_ASSERT(state.sources >= DebugLayerSource::Nodes,
        "Ui::DebugLayer::currentHighlightedNodes():" << DebugLayerSource::Nodes << "not enabled", {});
    /* Technically not required (currentInspectedNode() doesn't have it), but
       without access to the UI the layer will never be able to size the
       bitmask properly, which could lead to unwanted OOB access in user
       code */
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::currentHighlightedNodes(): layer not part of a user interface", {});
    return state.currentHighlightedNodes;
}

DebugLayer& DebugLayer::clearHighlightedNodes() {
    const State& state = *_state;
    CORRADE_ASSERT(state.sources >= DebugLayerSource::Nodes,
        "Ui::DebugLayer::clearHighlightedNodes():" << DebugLayerSource::Nodes << "not enabled", *this);
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::clearHighlightedNodes(): layer not part of a user interface", *this);

    state.currentHighlightedNodes.resetAll();

    /* If this is a subclass that draws, trigger an update so the highlights
       are hidden */
    /** @todo do only if anything set, once any() exists on BitArrayView */
    if(doFeatures() >= LayerFeature::Draw)
        setNeedsUpdate(LayerState::NeedsDataUpdate);

    return *this;
}

bool DebugLayer::highlightNode(const NodeHandle node) {
    State& state = *_state;
    /* Handles with zero generation are never valid, and their bit pattern
       might get internally abused to store other information, so disallow
       them. OTOH I feel this isn't important to mention in highlightNode()
       docs, as it's a low-level property most users don't need to be aware of.
       This check is also a superset of a check for NodeHandle::Null, which is
       not allowed either. */
    CORRADE_ASSERT(nodeHandleGeneration(node),
        "Ui::DebugLayer::highlightNode(): invalid handle" << node, {});
    CORRADE_ASSERT(state.sources >= DebugLayerSource::Nodes,
        "Ui::DebugLayer::highlightNode():" << DebugLayerSource::Nodes << "not enabled", {});
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::highlightNode(): layer not part of a user interface", {});

    const UnsignedInt nodeId = nodeHandleId(node);
    if(nodeId < state.nodes.size() && node == state.nodes[nodeId].handle) {
        highlightNodeInternal(nodeId);
        return true;
    }

    return false;
}

void DebugLayer::highlightNodeInternal(const UnsignedInt nodeId) {
    State& state = *_state;
    if(!state.currentHighlightedNodes[nodeId]) {
        state.currentHighlightedNodes.set(nodeId);

        /* If this is a subclass that draws, trigger an update so the colors
           are recalculated */
        if(doFeatures() >= LayerFeature::Draw)
            setNeedsUpdate(LayerState::NeedsDataUpdate);
    }
}

bool DebugLayer::clearHighlightedNode(const NodeHandle node) {
    State& state = *_state;
    /* Handles with zero generation are never valid, and their bit pattern
       might get internally abused to store other information, so disallow
       them. OTOH I feel this isn't important to mention in
       clearHighlightedNode() docs, as it's a low-level property most users
       don't need to be aware of. This check is also a superset of a check for
       NodeHandle::Null, which is not allowed either. */
    CORRADE_ASSERT(nodeHandleGeneration(node),
        "Ui::DebugLayer::clearHighlightedNode(): invalid handle" << node, {});
    CORRADE_ASSERT(state.sources >= DebugLayerSource::Nodes,
        "Ui::DebugLayer::clearHighlightedNode():" << DebugLayerSource::Nodes << "not enabled", {});
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::clearHighlightedNode(): layer not part of a user interface", {});

    const UnsignedInt nodeId = nodeHandleId(node);
    if(nodeId < state.nodes.size() && node == state.nodes[nodeId].handle) {
        clearHighlightedNodeInternal(nodeId);
        return true;
    }

    return false;
}

void DebugLayer::clearHighlightedNodeInternal(const UnsignedInt nodeId) {
    State& state = *_state;
    if(state.currentHighlightedNodes[nodeId]) {
        state.currentHighlightedNodes.reset(nodeId);

        /* If this is a subclass that draws, trigger an update so the colors
           are recalculated */
        if(doFeatures() >= LayerFeature::Draw)
            setNeedsUpdate(LayerState::NeedsDataUpdate);
    }
}

bool DebugLayer::highlightNodes(bool(*const condition)(const AbstractUserInterface&, NodeHandle)) {
    State& state = *_state;
    CORRADE_ASSERT(condition,
        "Ui::DebugLayer::highlightNodes(): condition is null", {});
    CORRADE_ASSERT(state.sources >= DebugLayerSource::Nodes,
        "Ui::DebugLayer::highlightNodes():" << DebugLayerSource::Nodes << "not enabled", {});
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::highlightNodes(): debug layer not part of a user interface", {});
    CORRADE_INTERNAL_ASSERT(state.currentHighlightedNodes.size() == state.nodes.size());

    bool called = false, updated = false;
    for(const Implementation::DebugLayerNode& node: state.nodes) {
        /* If the node we know about isn't actually valid anymore, skip */
        if(!ui().isHandleValid(node.handle))
            continue;

        /* Return true from the function even if we didn't actually call the
           condition because given node is already highlighted */
        called = true;
        const UnsignedInt nodeId = nodeHandleId(node.handle);
        if(!state.currentHighlightedNodes[nodeId] && condition(ui(), node.handle)) {
            state.currentHighlightedNodes.set(nodeId);
            updated = true;
        }
    }

    /* Mark the layer as needing an update only if this is a subclass that
       draws and we actually set at least one bit */
    if(updated && doFeatures() >= LayerFeature::Draw)
        setNeedsUpdate(LayerState::NeedsDataUpdate);

    return called;
}

bool DebugLayer::highlightNodesInternal(const AbstractLayer& layer, bool(*condition)(const AbstractLayer&, void(*)(), LayerDataHandle), void(*functor)()) {
    const State& state = *_state;
    CORRADE_ASSERT(functor, /* condition is a wrapper lambda, never null */
        "Ui::DebugLayer::highlightNodes(): condition is null", {});
    CORRADE_ASSERT(state.sources >= (DebugLayerSource::Nodes|DebugLayerSource::Layers),
        "Ui::DebugLayer::highlightNodes():" << ((DebugLayerSource::Nodes|DebugLayerSource::Layers) & ~state.sources) << "not enabled", {});
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::highlightNodes(): debug layer not part of a user interface", {});
    CORRADE_ASSERT(ui().isHandleValid(layer.handle()) && &ui().layer(layer.handle()) == &layer,
        "Ui::DebugLayer::highlightNodes(): layer not part of the same user interface", {});
    CORRADE_ASSERT(&layer != this,
        "Ui::DebugLayer::highlightNodes(): can't highlight with a condition on the debug layer itself", {});
    CORRADE_INTERNAL_ASSERT(state.currentHighlightedNodes.size() == state.nodes.size());

    /* If this is a layer we don't know about yet, don't do anything. This is a
       valid use (such as highlighting too early, similarly as with nodes being
       skipped if not yet known) so it isn't an assert. */
    if(layerHandleId(layer.handle()) >= state.layers.size() ||
       layer.handle() != state.layers[layerHandleId(layer.handle())].handle)
        return false;

    const UnsignedInt capacity = layer.capacity();
    const Containers::StridedArrayView1D<const UnsignedShort> generations = layer.generations();
    bool called = false, updated = false;
    for(UnsignedInt dataId = 0; dataId != capacity; ++dataId) {
        /* If given slot doesn't actually contain a valid data, skip */
        const LayerDataHandle data = layerDataHandle(dataId, generations[dataId]);
        if(!layer.isHandleValid(data))
            continue;

        /* If the data is not attached anywhere, is attached to a node with
           index we don't know about yet, is attached to a node which has a
           different generation from what we remembered, or if it matches the
           handle we know but is actually not valid anymore, skip */
        const NodeHandle node = layer.node(data);
        if(node == NodeHandle::Null ||
           nodeHandleId(node) >= state.nodes.size() ||
           node != state.nodes[nodeHandleId(node)].handle ||
           !ui().isHandleValid(node))
            continue;

        /* Return true from the function even if we didn't actually call the
           condition because given node is already highlighted */
        called = true;
        const UnsignedInt nodeId = nodeHandleId(node);
        if(!state.currentHighlightedNodes[nodeId] && condition(layer, functor, data)) {
            state.currentHighlightedNodes.set(nodeId);
            updated = true;
        }
    }

    /* Mark the layer as needing an update only if this is a subclass that
       draws and we actually set at least one bit */
    if(updated && doFeatures() >= LayerFeature::Draw)
        setNeedsUpdate(LayerState::NeedsDataUpdate);

    return called;
}

bool DebugLayer::highlightNodesInternal(const AbstractLayouter& layouter, bool(*condition)(const AbstractLayouter&, void(*)(), LayouterDataHandle), void(*functor)()) {
    const State& state = *_state;
    CORRADE_ASSERT(functor, /* condition is a wrapper lambda, never null */
        "Ui::DebugLayer::highlightNodes(): condition is null", {});
    CORRADE_ASSERT(state.sources >= (DebugLayerSource::Nodes|DebugLayerSource::Layouters),
        "Ui::DebugLayer::highlightNodes():" << ((DebugLayerSource::Nodes|DebugLayerSource::Layouters) & ~state.sources) << "not enabled", {});
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::highlightNodes(): debug layer not part of a user interface", {});
    CORRADE_ASSERT(ui().isHandleValid(layouter.handle()) && &ui().layouter(layouter.handle()) == &layouter,
        "Ui::DebugLayer::highlightNodes(): layouter not part of the same user interface", {});
    CORRADE_INTERNAL_ASSERT(state.currentHighlightedNodes.size() == state.nodes.size());

    /* If this is a layouter we don't know about yet, don't do anything. This
       is a valid use (such as highlighting too early, similarly as with nodes
       being skipped if not yet known) so it isn't an assert. */
    if(layouterHandleId(layouter.handle()) >= state.layouters.size() ||
       layouter.handle() != state.layouters[layouterHandleId(layouter.handle())].handle)
        return false;

    const UnsignedInt capacity = layouter.capacity();
    const Containers::StridedArrayView1D<const UnsignedShort> generations = layouter.generations();
    bool called = false, updated = false;
    for(UnsignedInt dataId = 0; dataId != capacity; ++dataId) {
        /* If given slot doesn't actually contain a valid data, skip */
        const LayouterDataHandle data = layouterDataHandle(dataId, generations[dataId]);
        if(!layouter.isHandleValid(data))
            continue;

        /* If the data is assigned to a node with index we don't know about
           yet, is attached to a node which has a different generation from
           what we remembered, or if it matches the handle we know but is
           actually not valid anymore, skip. Layouts can't be not assigned, so
           there's one less check compared to layer data above. */
        const NodeHandle node = layouter.node(data);
        CORRADE_INTERNAL_DEBUG_ASSERT(node != NodeHandle::Null);
        if(nodeHandleId(node) >= state.nodes.size() ||
           node != state.nodes[nodeHandleId(node)].handle ||
           !ui().isHandleValid(node))
            continue;

        /* Return true from the function even if we didn't actually call the
           condition because given node is already highlighted */
        called = true;
        const UnsignedInt nodeId = nodeHandleId(node);
        if(!state.currentHighlightedNodes[nodeId] && condition(layouter, functor, data)) {
            state.currentHighlightedNodes.set(nodeId);
            updated = true;
        }
    }

    /* Mark the layer as needing an update only if this is a subclass that
       draws and we actually set at least one bit */
    if(updated && doFeatures() >= LayerFeature::Draw)
        setNeedsUpdate(LayerState::NeedsDataUpdate);

    return called;
}

bool DebugLayer::highlightNodesInternal(const AbstractAnimator& animator, bool(*condition)(const AbstractAnimator&, void(*)(), AnimatorDataHandle), void(*functor)()) {
    const State& state = *_state;
    CORRADE_ASSERT(functor, /* condition is a wrapper lambda, never null */
        "Ui::DebugLayer::highlightNodes(): condition is null", {});
    CORRADE_ASSERT(state.sources >= (DebugLayerSource::Nodes|DebugLayerSource::Animators),
        "Ui::DebugLayer::highlightNodes():" << ((DebugLayerSource::Nodes|DebugLayerSource::Animators) & ~state.sources) << "not enabled", {});
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::highlightNodes(): debug layer not part of a user interface", {});
    CORRADE_ASSERT(ui().isHandleValid(animator.handle()) && &ui().animator(animator.handle()) == &animator,
        "Ui::DebugLayer::highlightNodes(): animator not part of the same user interface", {});
    CORRADE_ASSERT(animator.features() >= AnimatorFeature::NodeAttachment,
        "Ui::DebugLayer::highlightNodes(): only animators with" << AnimatorFeature::NodeAttachment << "can be used", {});
    CORRADE_INTERNAL_ASSERT(state.currentHighlightedNodes.size() == state.nodes.size());

    /* If this is an animator we don't know about yet, don't do anything. This
       is a valid use (such as highlighting too early, similarly as with nodes
       being skipped if not yet known) so it isn't an assert. */
    if(animatorHandleId(animator.handle()) >= state.animators.size() ||
       animator.handle() != state.animators[animatorHandleId(animator.handle())].handle)
        return false;

    const UnsignedInt capacity = animator.capacity();
    const Containers::StridedArrayView1D<const UnsignedShort> generations = animator.generations();
    bool called = false, updated = false;
    for(UnsignedInt dataId = 0; dataId != capacity; ++dataId) {
        /* If given slot doesn't actually contain a valid data, skip */
        const AnimatorDataHandle data = animatorDataHandle(dataId, generations[dataId]);
        if(!animator.isHandleValid(data))
            continue;

        /* If the data is not attached anywhere, is attached to a node with
           index we don't know about yet, is attached to a node which has a
           different generation from what we remembered, or if it matches the
           handle we know but is actually not valid anymore, skip */
        const NodeHandle node = animator.node(data);
        if(node == NodeHandle::Null ||
           nodeHandleId(node) >= state.nodes.size() ||
           node != state.nodes[nodeHandleId(node)].handle ||
           !ui().isHandleValid(node))
            continue;

        /* Return true from the function even if we didn't actually call the
           condition because given node is already highlighted */
        called = true;
        const UnsignedInt nodeId = nodeHandleId(node);
        if(!state.currentHighlightedNodes[nodeId] && condition(animator, functor, data)) {
            state.currentHighlightedNodes.set(nodeId);
            updated = true;
        }
    }

    /* Mark the layer as needing an update only if this is a subclass that
       draws and we actually set at least one bit */
    if(updated && doFeatures() >= LayerFeature::Draw)
        setNeedsUpdate(LayerState::NeedsDataUpdate);

    return called;
}

LayerFeatures DebugLayer::doFeatures() const {
    /* The events are used only if NodeInspect is enabled, but while that can
       be toggled at runtime, the value returned from features() shouldn't
       change so they're reported always */
    return LayerFeature::Event;
}

LayerStates DebugLayer::doState() const {
    const State& state = *_state;
    return state.sources & (DebugLayerSource::Nodes|
                            DebugLayerSource::Layers|
                            DebugLayerSource::Layouters|
                            DebugLayerSource::Animators) ?
        LayerState::NeedsCommonDataUpdate : LayerStates{};
}

void DebugLayer::doClean(const Containers::BitArrayView dataIdsToRemove) {
    /* Clear the currently inspected node if there is one and it's among the
       data IDs to remove */
    State& state = *_state;
    if(state.currentInspectedNode != NodeHandle::Null) {
        /* At this point the `highlightData` is valid if and only if it's not
           present in `dataIdsToRemove`. The doClean() gets called only once
           AbstractLayer already removes the marked data, thus for all set bits
           the data are already invalid. On the other hand, in doPreUpdate()
           that's called right after we update the `highlightData` to account
           for node removal / creation, so it should never contain handles that
           became invalid earlier than in the immediately preceding clean
           call. */
        const LayerDataHandle data = state.nodes[nodeHandleId(state.currentInspectedNode)].highlightData;
        if(data != LayerDataHandle::Null) {
            if(dataIdsToRemove[layerDataHandleId(data)]) {
                state.currentInspectedNode = NodeHandle::Null;
                /* This "just works" without having to explicitly trigger
                   NeedsDataUpdate, because if given inspected node is removed,
                   the data containing the highlight quad for it are removed
                   too, which on its own triggers NeedsDataUpdate */
            }
            CORRADE_INTERNAL_ASSERT(isHandleValid(data) == !dataIdsToRemove[layerDataHandleId(data)]);
        }
    }

    /* Not going over `nodes` and updating now-potentially-invalid
       `highlightData` handles, as doPreUpdate() has a similar loop anyway,
       where it also does the opposite, i.e. adding new handles for new nodes,
       so it'd be a wasteful work to do here as well */
}

void DebugLayer::doPreUpdate(LayerStates) {
    CORRADE_ASSERT(hasUi(),
        "Ui::DebugLayer::preUpdate(): layer not part of a user interface", );

    const AbstractUserInterface& ui = this->ui();
    State& state = *_state;

    if(state.sources >= DebugLayerSource::Nodes) {
        const UnsignedInt nodeCapacity = ui.nodeCapacity();
        const Containers::StridedArrayView1D<const UnsignedShort> nodeGenerations = ui.nodeGenerations();
        if(state.nodes.size() < nodeCapacity) {
            /** @todo ugh, this is duplicated between here and setNodeName(),
                unify somehow */
            CORRADE_INTERNAL_ASSERT(state.currentHighlightedNodes.size() == state.nodes.size());
            arrayResize(state.nodes, ValueInit, nodeCapacity);
            arrayResize(state.nodesToHighlightStorage, ValueInit, (nodeCapacity + 7)/8);
            state.currentHighlightedNodes = Containers::MutableBitArrayView{state.nodesToHighlightStorage.data(), 0, nodeCapacity};
        }

        for(std::size_t i = 0; i != state.nodes.size(); ++i) {
            const NodeHandle handle = nodeHandle(i, nodeGenerations[i]);

            /* If the node we remembered is different from the current one,
               reset its properties. If the current one is valid, remember its
               handle. */
            Implementation::DebugLayerNode& node = state.nodes[i];
            if(node.handle != handle) {
                /* Reset only if we actually remembered something before, reset
                   also the highlight if there was any. Currently inspected
                   node got reset in doClean() already. */
                if(node.handle != NodeHandle::Null) {
                    node = {};
                    state.currentHighlightedNodes.reset(i);
                    /* Same as with doClean(), this "just works" without having
                       to explicitly trigger NeedsDataUpdate, because if given
                       highlighted node is removed, the data containing the
                       highlight quad for it are removed too, which on its own
                       triggers NeedsDataUpdate. However the
                       currentHighlightedNodes bit needs to be reset to avoid
                       marking any future node that recycles given index. */
                    /** @todo ideally this would be done in doClean() already,
                        however that function is cleaned only once the node
                        attachments are already lost for the removed data, thus
                        it's not possible to know which nodes should get the
                        highlights removed */
                }
                if(ui.isHandleValid(handle))
                    node.handle = handle;
            }

            /* If node inspect is enabled or the node is among highlighted,
               create new data if the node doesn't have it yet. Data for
               removed nodes are pruned automatically in clean() and we're
               replacing the whole DebugLayerNode contents above so the
               highlightData handle is always either valid or null. */
            if((state.flags >= DebugLayerFlag::NodeInspect || state.currentHighlightedNodes[i]) && node.handle != NodeHandle::Null && node.highlightData == LayerDataHandle::Null) {
                CORRADE_INTERNAL_DEBUG_ASSERT(ui.isHandleValid(handle));
                node.handle = handle;
                node.highlightData = dataHandleData(create(handle));
            } else CORRADE_INTERNAL_DEBUG_ASSERT(node.highlightData == LayerDataHandle::Null || isHandleValid(node.highlightData));
        }
    }

    if(state.sources >= DebugLayerSource::Layers) {
        const UnsignedInt layerCapacity = ui.layerCapacity();
        const Containers::StridedArrayView1D<const UnsignedByte> layerGenerations = ui.layerGenerations();
        if(state.layers.size() < layerCapacity)
            arrayResize(state.layers, ValueInit, layerCapacity);

        for(std::size_t i = 0; i != state.layers.size(); ++i) {
            const LayerHandle handle = layerHandle(i, layerGenerations[i]);

            /* If the layer we remembered is different from the current one,
               reset its properties. If the current one is valid, remember its
               handle. */
            Implementation::DebugLayerLayer& layer = state.layers[i];
            if(layer.handle != handle) {
                if(layer.handle != LayerHandle::Null)
                    layer = Implementation::DebugLayerLayer{};
                if(ui.isHandleValid(handle))
                    layer.handle = handle;
            }
        }
    }

    if(state.sources >= DebugLayerSource::Layouters) {
        const UnsignedInt layouterCapacity = ui.layouterCapacity();
        const Containers::StridedArrayView1D<const UnsignedByte> layouterGenerations = ui.layouterGenerations();
        if(state.layouters.size() < layouterCapacity)
            arrayResize(state.layouters, ValueInit, layouterCapacity);

        for(std::size_t i = 0; i != state.layouters.size(); ++i) {
            const LayouterHandle handle = layouterHandle(i, layouterGenerations[i]);

            /* If the layouter we remembered is different from the current one,
               reset its properties. If the current one is valid, remember its
               handle. */
            Implementation::DebugLayerLayouter& layouter = state.layouters[i];
            if(layouter.handle != handle) {
                if(layouter.handle != LayouterHandle::Null)
                    layouter = Implementation::DebugLayerLayouter{};
                if(ui.isHandleValid(handle))
                    layouter.handle = handle;
            }
        }
    }

    if(state.sources >= DebugLayerSource::Animators) {
        const UnsignedInt animatorCapacity = ui.animatorCapacity();
        const Containers::StridedArrayView1D<const UnsignedByte> animatorGenerations = ui.animatorGenerations();
        if(state.animators.size() < animatorCapacity)
            arrayResize(state.animators, ValueInit, animatorCapacity);

        for(std::size_t i = 0; i != state.animators.size(); ++i) {
            const AnimatorHandle handle = animatorHandle(i, animatorGenerations[i]);

            /* If the animator we remembered is different from the current one,
               reset its properties. If the current one is valid, remember its
               handle. */
            Implementation::DebugLayerAnimator& animator = state.animators[i];
            if(animator.handle != handle) {
                if(animator.handle != AnimatorHandle::Null)
                    animator = Implementation::DebugLayerAnimator{};
                if(ui.isHandleValid(handle))
                    animator.handle = handle;
            }
        }
    }
}

void DebugLayer::doUpdate(const LayerStates states, const Containers::StridedArrayView1D<const UnsignedInt>& dataIds, const Containers::StridedArrayView1D<const UnsignedInt>&, const Containers::StridedArrayView1D<const UnsignedInt>&, const Containers::StridedArrayView1D<const Vector2>& nodeOffsets, const Containers::StridedArrayView1D<const Vector2>& nodeSizes, const Containers::StridedArrayView1D<const Float>&, Containers::BitArrayView, const Containers::StridedArrayView1D<const Vector2>&, const Containers::StridedArrayView1D<const Vector2>&, const Containers::StridedArrayView1D<const Vector2>&, const Containers::StridedArrayView1D<const Vector2>&) {
    /* NeedsCommonDataUpdate is handled in doPreUpdate() above */

    /* If we're not meant to draw, there's nothing to do. There's also nothing
       to do if nothing relevant needs to be updated -- if the set of
       higlighted nodes would change, NeedsDataUpdate gets set, and if anything
       that affects the quad offset/size or order would change, the other two
       would. We don't care about opacity or any other changes.

       Compared to BaseLayer, TextLayer etc., the vertex buffer is filled in
       the order the data are drawn, and the index buffer remains static, only
       potentially getting larger. This is done because the DebugLayer data are
       attached to *all* existing nodes, but usually only a very small subset
       of them actually draws a higlight quad. Filling up a vertex buffer for
       all nodes would thus be an unnecessary waste of memory.

       The LayerState checks should be kept in sync with DebugLayerGL's
       doUpdate(). */
    if(!(doFeatures() >= LayerFeature::Draw) ||
       (!(states >= LayerState::NeedsDataUpdate) &&
        !(states >= LayerState::NeedsNodeOffsetSizeUpdate) &&
        !(states >= LayerState::NeedsNodeOrderUpdate)))
        return;

    State& state = *_state;

    /* Resize the vertex buffer for the count of nodes marked for higlighting,
       plus one more if the currently inspected node isn't among those already.
       In general not all marked nodes will be visible so this is an upper
       bound. */
    const UnsignedInt maxHighlightCount = state.currentHighlightedNodes.count() +
        (state.currentInspectedNode != NodeHandle::Null && !state.currentHighlightedNodes[nodeHandleId(state.currentInspectedNode)] ? 1 : 0);
    arrayResize(state.highlightedNodeVertices, NoInit, maxHighlightCount*4);

    /* Generate quad vertices for all highlighted nodes and remember running
       offsets for each data ID. Data that don't draw anything will have the
       corresponding range empty. */
    arrayResize(state.highlightedNodeDrawOffsets, NoInit, dataIds.size() + 1);
    const Containers::StridedArrayView1D<const NodeHandle> nodes = this->nodes();
    UnsignedInt offset = 0;
    for(std::size_t i = 0; i != dataIds.size(); ++i) {
        state.highlightedNodeDrawOffsets[i] = offset;

        /* If the node isn't inspected or highlighted, nothing to do besides
           saving the offset above */
        const NodeHandle node = nodes[dataIds[i]];
        const UnsignedInt nodeId = nodeHandleId(node);
        if(node != state.currentInspectedNode && !state.currentHighlightedNodes[nodeId])
            continue;

        /* Use the node highlight color if it's the currently highlighted
           node */
        Color4 color{NoInit};
        if(node == state.currentInspectedNode) {
            color = state.nodeInspectColor;

        /* Otherwise sample the RGB colormap and premultiply the result with
           the common alpha */
        } else {
            const Float sample = nodeId*state.nodeHighlightColorMapScale/(state.nodes.size() - 1);
            color = Color4{
                /** @todo might want to switch to sampleSrgb() once everything
                    is sRGB-ready */
                TextureTools::sampleLinear(state.nodeHighlightColorMap,
                    /* Use the fraction only if the sample is actually outside
                       of the [0, 1] range, as otherwise sampling at exactly
                       1.0 (which happens with the default scale of 1 and the
                       highest known node ID) would effectively wrap around to
                       0.0, producing the same color for both the first and
                       last node. */
                    sample > 1.0f ? Math::fract(sample) : sample),
                state.nodeHighlightColorMapAlpha
            }.premultiplied();
        }

        const Vector2 min = nodeOffsets[nodeId];
        const Vector2 max = min + nodeSizes[nodeId];
        for(UnsignedByte j = 0; j != 4; ++j) {
            /* ✨ */
            state.highlightedNodeVertices[offset*4 + j].position = Math::lerp(min, max, BitVector2{j});
            state.highlightedNodeVertices[offset*4 + j].color = color;
        }

        ++offset;
    }

    /* Shrink the vertex buffer to contain only what's already drawn to not
       needlessly upload garbage in the unused suffix to the GPU */
    CORRADE_INTERNAL_ASSERT(offset <= maxHighlightCount);
    arrayRemoveSuffix(state.highlightedNodeVertices, (maxHighlightCount - offset)*4);

    /* If there are no nodes to highlight, there's nothing to do. Make the
       draw offsets empty to signalize that to doDraw() in DebugLayerGL. */
    if(!offset) {
        arrayClear(state.highlightedNodeDrawOffsets);
        return;
    }

    /* Remember the total quad count so doDraw() can query two offsets for
       the draw range without any special casing */
    state.highlightedNodeDrawOffsets[dataIds.size()] = offset;

    /* If there isn't enough vertices for how much we're drawing, add more */
    if(state.highlightedNodeIndices.size() < offset*6) {
        UnsignedInt quadOffset = state.highlightedNodeIndices.size()/6;
        arrayResize(state.highlightedNodeIndices, NoInit, offset*6);

        /* Quad vertices ordered the same way as in BaseLayer */
        for(; quadOffset != offset; ++quadOffset) {
            /* 0---1 0---2 5
               |   | |  / /|
               |   | | / / |
               |   | |/ /  |
               2---3 1 3---4 */
            state.highlightedNodeIndices[quadOffset*6 + 0] = quadOffset*4 + 0;
            state.highlightedNodeIndices[quadOffset*6 + 1] = quadOffset*4 + 2;
            state.highlightedNodeIndices[quadOffset*6 + 2] = quadOffset*4 + 1;
            state.highlightedNodeIndices[quadOffset*6 + 3] = quadOffset*4 + 2;
            state.highlightedNodeIndices[quadOffset*6 + 4] = quadOffset*4 + 3;
            state.highlightedNodeIndices[quadOffset*6 + 5] = quadOffset*4 + 1;
        }
    }
}

void DebugLayer::doPointerPressEvent(const UnsignedInt dataId, PointerEvent& event) {
    /* If node inspect isn't enabled, the event isn't primary or it fell
       through from somewhere else, nothing to do */
    State& state = *_state;
    if(!(state.flags >= DebugLayerFlag::NodeInspect) ||
       !event.isPrimary() ||
       event.isFallthrough())
        return;

    /* Node inspect */
    if(event.pointer() <= state.nodeInspectPointers && event.modifiers() == state.nodeInspectModifiers) {
        /* If the node that's clicked on is currently being inspected, remove
           the highlight */
        const NodeHandle nodeHandle = nodes()[dataId];
        if(state.currentInspectedNode == nodeHandle)
            inspectNodeInternal(NodeHandle::Null, {});

        /* Otherwise inspect the node. If NodeInspectSkipNoData is enabled in
           flags, the function doesn't print anything and returns false if
           there's no data, layout or animation attached. In that case return
           without accepting the event so it propagates further. */
        else if(!inspectNodeInternal(nodeHandle, state.flags & DebugLayerFlag::NodeInspectSkipNoData))
            return;

    /* Node highlight. In case the highlight gesture overlaps with inspect,
       inspect gets a priority. */
    } else if(event.pointer() <= state.nodeHighlightPointers && event.modifiers() == state.nodeHighlightModifiers) {
        /* If the node that's clicked on is currently highlighted, remove the
           highlight. Assuming update() is called implicitly before the event
           handler, the class knows about this node handle already. */
        const NodeHandle nodeHandle = nodes()[dataId];
        const UnsignedInt nodeId = nodeHandleId(nodeHandle);
        CORRADE_INTERNAL_ASSERT(nodeId < state.currentHighlightedNodes.size() && nodeHandle == state.nodes[nodeId].handle);
        if(state.currentHighlightedNodes[nodeId])
            clearHighlightedNodeInternal(nodeId);

        /* Otherwise highlight the node. The NodeInspectSkipNoData flag doesn't
           have any effect here, as highlighting would need to enumerate data
           attachments like inspect does. */
        else highlightNodeInternal(nodeId);

    /* Unrecognized gesture, don't accept the event */
    } else return;

    /* Accept the event to prevent it from propagating to other nodes, even in
       case we're clicking second time to remove the highlight */
    event.setAccepted();
}

}}
