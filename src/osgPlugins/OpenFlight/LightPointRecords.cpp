/* -*-c++-*- OpenSceneGraph - Copyright (C) 1998-2006 Robert Osfield
 *
 * This library is open source and may be redistributed and/or modified under
 * the terms of the OpenSceneGraph Public License (OSGPL) version 0.0 or
 * (at your option) any later version.  The full license is in LICENSE file
 * included with this distribution, and on the openscenegraph.org website.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * OpenSceneGraph Public License for more details.
*/

//
// OpenFlight® loader for OpenSceneGraph
//
//  Copyright (C) 2005-2007  Brede Johansen
//

#include <osgSim/MultiSwitch>
#include <osgSim/LightPointSystem>
#include <osgSim/LightPointNode>
#include <osg/Texture2D>
#include <osg/NodeVisitor>
#include <osg/ValueObject>
#include <cmath>
#include "Registry.h"
#include "Document.h"
#include "RecordInputStream.h"
#include "LightPointUserValues.h"

using namespace flt;

namespace
{
bool positiveDuration(double value)
{
    return std::isfinite(value) && value > 0.0;
}

osgSim::BlinkSequence* makeBlinkSequence(double period, double enabled, double phase)
{
    if (!positiveDuration(period) || !std::isfinite(enabled)) return NULL;
    osg::ref_ptr<osgSim::BlinkSequence> sequence = new osgSim::BlinkSequence;
    sequence->setDataVariance(osg::Object::DYNAMIC);
    if (std::isfinite(phase)) sequence->setPhaseShift(phase);
    enabled = osg::clampBetween(enabled, 0.0, period);
    if (enabled < period) sequence->addPulse(period-enabled, osg::Vec4(0,0,0,0));
    if (enabled > 0.0) sequence->addPulse(enabled, osg::Vec4(1,1,1,1));
    return sequence.release();
}

class AssignLightPointSystem : public osg::NodeVisitor
{
public:
    AssignLightPointSystem(osgSim::LightPointSystem* system):
        osg::NodeVisitor(TRAVERSE_ALL_CHILDREN), _system(system)
    {
        setNodeMaskOverride(~0u);
    }

    virtual void apply(osg::Node& node)
    {
        osgSim::LightPointNode* lights = dynamic_cast<osgSim::LightPointNode*>(&node);
        if (lights && !lights->getLightPointSystem())
            lights->setLightPointSystem(_system);
        traverse(node);
    }

private:
    osgSim::LightPointSystem* _system;
};
}

/** LightPoint
*/
class LightPoint : public PrimaryRecord
{
    enum Directionality
    {
        OMNIDIRECTIONAL = 0,
        UNIDIRECTIONAL = 1,
        BIDIRECTIONAL = 2
    };

    // flags
    enum Flags
    {
                                                // bit 0 = reserved
        NO_BACK_COLOR    = 0x80000000u >> 1,        // bit 1 = no back color
                                                // bit 2 = reserved
        CALLIGRAPHIC    = 0x80000000u >> 3,        // bit 3 = calligraphic proximity occulting
        REFLECTIVE        = 0x80000000u >> 4,        // bit 4 = reflective, non-emissive point
                                                // bit 5-7 = randomize intensity
                                                //   0 = never
                                                //     1 = low
                                                //   2 = medium
                                                //   3 = high
        PERSPECTIVE        = 0x80000000u >> 8,        // bit 8 = perspective mode
        FLASHING        = 0x80000000u >> 9,        // bit 9 = flashing
        ROTATING        = 0x80000000u >> 10,    // bit 10 = rotating
        ROTATE_CC        = 0x80000000u >> 11,    // bit 11 = rotate counter clockwise
                                                // bit 12 = reserved
                                                // bit 13-14 = quality
                                                //   0 = low
                                                //     1 = medium
                                                //   2 = high
                                                //   3 = undefined
        VISIBLE_DAY        = 0x80000000u >> 15,    // bit 15 = visible during day
        VISIBLE_DUSK    = 0x80000000u >> 16,    // bit 16 = visible during dusk
        VISIBLE_NIGHT    = 0x80000000u >> 17        // bit 17 = visible during night
                                                // bit 18-31 = spare
    };


    int16   _material;
    int16   _feature;
    osg::Vec4f _backColor;
    int32   _displayMode;
    float32 _intensityFront;
    float32 _intensityBack;
    float32 _minDefocus;
    float32 _maxDefocus;
    int32   _fadeMode;
    int32   _fogPunchMode;
    int32   _directionalMode;
    int32   _rangeMode;
    float32 _minPixelSize;
    float32 _maxPixelSize;
    float32 _actualSize;
    float32 _transparentFalloff;
    float32 _transparentFalloffExponent;
    float32 _transparentFalloffScalar;
    float32 _transparentFalloffClamp;
    float32 _fog;
    float32 _fogIntensity;
    float32 _sizeDifferenceThreshold;
    int32   _directionality;
    float32 _lobeHorizontal;
    float32 _lobeVertical;
    float32 _lobeRoll;
    float32 _falloff;
    float32 _ambientIntensity;
    float32 _animationPeriod;
    float32 _animationPhaseDelay;
    float32 _animationPeriodEnable;
    float32 _significance;
    int32   _drawOrder;
    uint32  _flags;
    osg::Vec3f _animationAxis;

    osg::ref_ptr<osgSim::LightPointNode> _lpn;

public:

    LightPoint():
        _material(0),
        _feature(0),
        _backColor(1.0f,1.0f,1.0f,1.0f),
        _displayMode(0),
        _intensityFront(0.0f),
        _intensityBack(0.0f),
        _minDefocus(0.0f),
        _maxDefocus(0.0f),
        _fadeMode(0),
        _fogPunchMode(0),
        _directionalMode(0),
        _rangeMode(0),
        _minPixelSize(0.0f),
        _maxPixelSize(0.0f),
        _actualSize(0.0f),
        _transparentFalloff(0.0f),
        _transparentFalloffExponent(0.0f),
        _transparentFalloffScalar(0.0f),
        _transparentFalloffClamp(0.0f),
        _fog(0.0f),
        _fogIntensity(0.0f),
        _sizeDifferenceThreshold(0.0f),
        _directionality(0),
        _lobeHorizontal(0.0f),
        _lobeVertical(0.0f),
        _lobeRoll(0.0f),
        _falloff(0.0f),
        _ambientIntensity(0.0f),
        _animationPeriod(0.0f),
        _animationPhaseDelay(0.0f),
        _animationPeriodEnable(0.0f),
        _significance(0.0f),
        _drawOrder(0),
        _flags(0),
        _animationAxis(0.0f,0.0f,1.0f)
    {}

    META_Record(LightPoint)

    META_setID(_lpn)
    META_setComment(_lpn)
    META_dispose(_lpn)

    // Add lightpoint, add two if bidirectional.
    virtual void addVertex(Vertex& vertex)
    {
        osgSim::LightPoint lp;
        lp._position = vertex._coord;
        lp._radius = 0.5f * _actualSize;
        lp._intensity = _intensityFront;

        // color
        lp._color = (vertex.validColor()) ? vertex._color : osg::Vec4(1,1,1,1);

        // sector
        bool directional = (_directionality==UNIDIRECTIONAL) || (_directionality==BIDIRECTIONAL);
        if (directional && vertex.validNormal())
        {
            lp._sector = new osgSim::DirectionalSector(
                vertex._normal,
                osg::DegreesToRadians(_lobeHorizontal),
                osg::DegreesToRadians(_lobeVertical),
                osg::DegreesToRadians(_lobeRoll));
        }

        // if the flashing or rotating bit is set in the flags, add a blink sequence
        if ((_flags & FLASHING) || (_flags & ROTATING))
        {
            lp._blinkSequence = makeBlinkSequence(
                _animationPeriod, _animationPeriodEnable, _animationPhaseDelay);
        }

        _lpn->addLightPoint(lp);

        // Create a new lightpoint if bi-directional.
        if ((_directionality==BIDIRECTIONAL) && vertex.validNormal())
        {
            // back intensity
            lp._intensity = _intensityBack;

            // back color
            if (!(_flags & NO_BACK_COLOR))
                lp._color = _backColor;

            // back sector
            lp._sector = new osgSim::DirectionalSector(
                -vertex._normal,
                osg::DegreesToRadians(_lobeHorizontal),
                osg::DegreesToRadians(_lobeVertical),
                osg::DegreesToRadians(_lobeRoll));

            _lpn->addLightPoint(lp);
        }
    }

protected:

    virtual ~LightPoint() {}

    virtual void readRecord(RecordInputStream& in, Document& document)
    {
        std::string id = in.readString(8);
        _material = in.readInt16();
        _feature = in.readInt16();

        int32 backColorIndex = in.readInt32();

        _backColor = document.getColorPool() ?
                            document.getColorPool()->getColor(backColorIndex) :
                            osg::Vec4(1.0f, 1.0f, 1.0f, 1.0f);

        _displayMode = in.readInt32();
        _intensityFront = in.readFloat32();
        _intensityBack = in.readFloat32();
        _minDefocus = in.readFloat32();
        _maxDefocus = in.readFloat32();
        _fadeMode = in.readInt32();
        _fogPunchMode = in.readInt32();
        _directionalMode = in.readInt32();
        _rangeMode = in.readInt32();
        _minPixelSize = in.readFloat32(); // * document.unitScale();
        _maxPixelSize = in.readFloat32(); // * document.unitScale();
        // Actual size is a database-unit diameter, unlike the pixel clamps.
        _actualSize = in.readFloat32() * document.unitScale();
        _transparentFalloff = in.readFloat32();
        _transparentFalloffExponent = in.readFloat32();
        _transparentFalloffScalar = in.readFloat32();
        _transparentFalloffClamp = in.readFloat32();
        _fog = in.readFloat32();
        _fogIntensity = in.readFloat32(); // Reserved in 15.8, fog intensity in the appearance palette
        _sizeDifferenceThreshold = in.readFloat32();
        _directionality = in.readInt32();
        _lobeHorizontal = in.readFloat32();
        _lobeVertical = in.readFloat32();
        _lobeRoll = in.readFloat32();
        _falloff = in.readFloat32();
        _ambientIntensity = in.readFloat32();
        _animationPeriod = in.readFloat32();
        _animationPhaseDelay = in.readFloat32();
        _animationPeriodEnable = in.readFloat32();
        _significance = in.readFloat32();
        _drawOrder = in.readInt32();
        _flags = in.readUInt32(0);
        _animationAxis = in.readVec3f();

        _lpn = new osgSim::LightPointNode;
        _lpn->setName(id);
        _lpn->setMinPixelSize(_minPixelSize);
        _lpn->setMaxPixelSize(_maxPixelSize);

        // Keep the fields osgSim has no place for, so that the writer can write them back
        if (document.getPreserveLightPointAttrsAsUserData())
        {
            using namespace lpuv;
            _lpn->setUserValue(SURFACE_MATERIAL, (int)_material);
            _lpn->setUserValue(FEATURE_ID, (int)_feature);
            _lpn->setUserValue(DISPLAY_MODE, (int)_displayMode);
            _lpn->setUserValue(BACK_INTENSITY, (float)_intensityBack);
            _lpn->setUserValue(MIN_DEFOCUS, (float)_minDefocus);
            _lpn->setUserValue(MAX_DEFOCUS, (float)_maxDefocus);
            _lpn->setUserValue(FADING_MODE, (int)_fadeMode);
            _lpn->setUserValue(FOG_PUNCH_MODE, (int)_fogPunchMode);
            _lpn->setUserValue(DIRECTIONAL_MODE, (int)_directionalMode);
            _lpn->setUserValue(RANGE_MODE, (int)_rangeMode);
            _lpn->setUserValue(TRANSPARENT_FALLOFF_PIXEL_SIZE, (float)_transparentFalloff);
            _lpn->setUserValue(TRANSPARENT_FALLOFF_EXPONENT, (float)_transparentFalloffExponent);
            _lpn->setUserValue(TRANSPARENT_FALLOFF_SCALAR, (float)_transparentFalloffScalar);
            _lpn->setUserValue(TRANSPARENT_FALLOFF_CLAMP, (float)_transparentFalloffClamp);
            _lpn->setUserValue(FOG_SCALAR, (float)_fog);
            _lpn->setUserValue(FOG_INTENSITY, (float)_fogIntensity);
            _lpn->setUserValue(SIZE_DIFFERENCE_THRESHOLD, (float)_sizeDifferenceThreshold);
            _lpn->setUserValue(DIRECTIONALITY, (int)_directionality);
            _lpn->setUserValue(HORIZONTAL_LOBE_ANGLE, (float)_lobeHorizontal);
            _lpn->setUserValue(VERTICAL_LOBE_ANGLE, (float)_lobeVertical);
            _lpn->setUserValue(LOBE_ROLL_ANGLE, (float)_lobeRoll);
            _lpn->setUserValue(DIRECTIONAL_FALLOFF_EXPONENT, (float)_falloff);
            _lpn->setUserValue(DIRECTIONAL_AMBIENT_INTENSITY, (float)_ambientIntensity);
            _lpn->setUserValue(ANIMATION_PERIOD, (float)_animationPeriod);
            _lpn->setUserValue(ANIMATION_PHASE_DELAY, (float)_animationPhaseDelay);
            _lpn->setUserValue(ANIMATION_ENABLED_PERIOD, (float)_animationPeriodEnable);
            _lpn->setUserValue(SIGNIFICANCE, (float)_significance);
            _lpn->setUserValue(DRAW_ORDER, (int)_drawOrder);
            _lpn->setUserValue(FLAGS, (unsigned int)_flags);
            _lpn->setUserValue(ANIMATION_AXIS, _animationAxis);
        }

        // Add to parent
        if (_parent.valid())
            _parent->addChild(*_lpn);
    }
};

REGISTER_FLTRECORD(LightPoint, LIGHT_POINT_OP)



/** IndexedLightPoint
*/
class IndexedLightPoint : public PrimaryRecord
{
    enum Directionality
    {
        OMNIDIRECTIONAL = 0,
        UNIDIRECTIONAL = 1,
        BIDIRECTIONAL = 2
    };

    // flags
    static const unsigned int NO_BACK_COLOR_BIT = 0x80000000u >> 1;

    osg::ref_ptr<osgSim::LightPointNode> _lpn;
    osg::ref_ptr<LPAppearance> _appearance;
    osg::ref_ptr<LPAnimation> _animation;
    double _unitScale;

public:

    IndexedLightPoint(): _unitScale(1.0) {}

    META_Record(IndexedLightPoint)

    META_setID(_lpn)
    META_setComment(_lpn)
    META_dispose(_lpn)

    // Add lightpoint, add two if bidirectional.
    virtual void addVertex(Vertex& vertex)
    {
        osgSim::LightPoint lp;

        if (_appearance.valid())
        {
            lp._position = vertex._coord;
            lp._radius = 0.5f * _appearance->actualSize * _unitScale;
            lp._intensity = _appearance->intensityFront;

            // color
            lp._color = (vertex.validColor()) ? vertex._color : osg::Vec4(1,1,1,1);

            // sector
            bool directional = (_appearance->directionality==UNIDIRECTIONAL) || (_appearance->directionality==BIDIRECTIONAL);
            if (directional && vertex.validNormal())
            {
                lp._sector = new osgSim::DirectionalSector(
                    vertex._normal,
                    osg::DegreesToRadians(_appearance->horizontalLobeAngle),
                    osg::DegreesToRadians(_appearance->verticalLobeAngle),
                    osg::DegreesToRadians(_appearance->lobeRollAngle));
            }

            // Blink sequence
            const osg::Vec4 frontColor = lp._color;
            lp._blinkSequence = makeAnimation(lp._color);

            _lpn->addLightPoint(lp);

            // Create a new lightpoint if bi-directional.
            if ((_appearance->directionality==BIDIRECTIONAL) && vertex.validNormal())
            {
                // back intensity
                lp._intensity = _appearance->intensityBack;

                // back color
                lp._color = (_appearance->flags & NO_BACK_COLOR_BIT) ?
                    frontColor : _appearance->backColor;
                lp._blinkSequence = makeAnimation(lp._color);

                // back sector
                lp._sector = new osgSim::DirectionalSector(
                    -vertex._normal,
                    osg::DegreesToRadians(_appearance->horizontalLobeAngle),
                    osg::DegreesToRadians(_appearance->verticalLobeAngle),
                    osg::DegreesToRadians(_appearance->lobeRollAngle));

                _lpn->addLightPoint(lp);
            }
        }
    }


protected:

    virtual ~IndexedLightPoint() {}

    osgSim::BlinkSequence* makeAnimation(osg::Vec4& baseColor)
    {
        if (!_animation.valid()) return NULL;
        if (_animation->animationType == LPAnimation::ROTATING ||
            _animation->animationType == LPAnimation::STROBE)
        {
            osgSim::BlinkSequence* sequence = makeBlinkSequence(_animation->animationPeriod,
                _animation->animationEnabledPeriod, _animation->animationPhaseDelay);
            if (sequence) sequence->setName(_animation->name);
            return sequence;
        }
        if (_animation->animationType != LPAnimation::FLASHING_SEQUENCE) return NULL;

        bool changesColor = false;
        for (LPAnimation::PulseArray::const_iterator i = _animation->sequence.begin();
             i != _animation->sequence.end(); ++i)
            if (i->state == LPAnimation::COLOR_CHANGE && positiveDuration(i->duration))
                changesColor = true;

        osg::ref_ptr<osgSim::BlinkSequence> sequence = new osgSim::BlinkSequence;
        sequence->setName(_animation->name);
        sequence->setDataVariance(osg::Object::DYNAMIC);
        if (std::isfinite(_animation->animationPhaseDelay))
            sequence->setPhaseShift(_animation->animationPhaseDelay);
        for (LPAnimation::PulseArray::const_iterator i = _animation->sequence.begin();
             i != _animation->sequence.end(); ++i)
        {
            if (!positiveDuration(i->duration)) continue;
            osg::Vec4 color;
            switch (i->state)
            {
                case LPAnimation::ON:
                    color = changesColor ? baseColor : osg::Vec4(1,1,1,1);
                    break;
                case LPAnimation::OFF: color = osg::Vec4(0,0,0,0); break;
                case LPAnimation::COLOR_CHANGE: color = i->color; break;
                default: continue;
            }
            sequence->addPulse(i->duration, color);
        }
        if (!positiveDuration(sequence->getPulsePeriod())) return NULL;
        // Blink colors multiply the point color. Normalize to white for absolute
        // color changes, including changes to channels that were initially zero.
        if (changesColor) baseColor.set(1,1,1,1);
        return sequence.release();
    }

    virtual void readRecord(RecordInputStream& in, Document& document)
    {
        _unitScale = document.unitScale();
        std::string id = in.readString(8);
        int32 appearanceIndex = in.readInt32();
        int32 animationIndex = in.readInt32();
        int32 drawOrder = in.readInt32();           // for calligraphic lights

        LightPointAppearancePool* lpAppearancePool = document.getOrCreateLightPointAppearancePool();
        _appearance = lpAppearancePool->get(appearanceIndex);

        LightPointAnimationPool* lpAnimationPool = document.getOrCreateLightPointAnimationPool();
        _animation = lpAnimationPool->get(animationIndex);

        _lpn = new osgSim::LightPointNode;
        _lpn->setName(id);

        // Keep the fields osgSim has no place for, so that the writer can write them back
        // (as an inline light point, palette-only fields such as visibility range are lost)
        if (document.getPreserveLightPointAttrsAsUserData())
        {
            using namespace lpuv;
            _lpn->setUserValue(DRAW_ORDER, (int)drawOrder);
            if (_appearance.valid())
            {
                _lpn->setUserValue(SURFACE_MATERIAL, (int)_appearance->materialCode);
                _lpn->setUserValue(FEATURE_ID, (int)_appearance->featureID);
                _lpn->setUserValue(DISPLAY_MODE, (int)_appearance->displayMode);
                _lpn->setUserValue(BACK_INTENSITY, (float)_appearance->intensityBack);
                _lpn->setUserValue(MIN_DEFOCUS, (float)_appearance->minDefocus);
                _lpn->setUserValue(MAX_DEFOCUS, (float)_appearance->maxDefocus);
                _lpn->setUserValue(FADING_MODE, (int)_appearance->fadingMode);
                _lpn->setUserValue(FOG_PUNCH_MODE, (int)_appearance->fogPunchMode);
                _lpn->setUserValue(DIRECTIONAL_MODE, (int)_appearance->directionalMode);
                _lpn->setUserValue(RANGE_MODE, (int)_appearance->rangeMode);
                _lpn->setUserValue(TRANSPARENT_FALLOFF_PIXEL_SIZE, (float)_appearance->transparentFalloffPixelSize);
                _lpn->setUserValue(TRANSPARENT_FALLOFF_EXPONENT, (float)_appearance->transparentFalloffExponent);
                _lpn->setUserValue(TRANSPARENT_FALLOFF_SCALAR, (float)_appearance->transparentFalloffScalar);
                _lpn->setUserValue(TRANSPARENT_FALLOFF_CLAMP, (float)_appearance->transparentFalloffClamp);
                _lpn->setUserValue(FOG_SCALAR, (float)_appearance->fogScalar);
                _lpn->setUserValue(FOG_INTENSITY, (float)_appearance->fogIntensity);
                _lpn->setUserValue(SIZE_DIFFERENCE_THRESHOLD, (float)_appearance->sizeDifferenceThreshold);
                _lpn->setUserValue(DIRECTIONALITY, (int)_appearance->directionality);
                _lpn->setUserValue(HORIZONTAL_LOBE_ANGLE, (float)_appearance->horizontalLobeAngle);
                _lpn->setUserValue(VERTICAL_LOBE_ANGLE, (float)_appearance->verticalLobeAngle);
                _lpn->setUserValue(LOBE_ROLL_ANGLE, (float)_appearance->lobeRollAngle);
                _lpn->setUserValue(DIRECTIONAL_FALLOFF_EXPONENT, (float)_appearance->directionalFalloffExponent);
                _lpn->setUserValue(DIRECTIONAL_AMBIENT_INTENSITY, (float)_appearance->directionalAmbientIntensity);
                _lpn->setUserValue(SIGNIFICANCE, (float)_appearance->significance);

                // Animation comes from the animation palette, add its type to the appearance flags
                const uint32 FLASHING = 0x80000000u >> 9, ROTATING = 0x80000000u >> 10, ROTATE_CC = 0x80000000u >> 11;
                uint32 flags = _appearance->flags;
                if (_animation.valid())
                {
                    if (_animation->animationType == LPAnimation::ROTATING)
                        flags |= ROTATING;
                    else
                        flags |= FLASHING;
                    if (_animation->flags & (0x80000000u >> 2))
                        flags |= ROTATE_CC;
                }
                _lpn->setUserValue(FLAGS, (unsigned int)flags);
            }
            if (_animation.valid())
            {
                _lpn->setUserValue(ANIMATION_PERIOD, (float)_animation->animationPeriod);
                _lpn->setUserValue(ANIMATION_PHASE_DELAY, (float)_animation->animationPhaseDelay);
                _lpn->setUserValue(ANIMATION_ENABLED_PERIOD, (float)_animation->animationEnabledPeriod);
                _lpn->setUserValue(ANIMATION_AXIS, _animation->axisOfRotation);
            }
        }

        if (_appearance.valid())
        {
            _lpn->setMinPixelSize(_appearance->minPixelSize);
            _lpn->setMaxPixelSize(_appearance->maxPixelSize);

            if (_appearance->texturePatternIndex != -1)
            {
                // Use point sprites for light points.
                _lpn->setPointSprite();

                TexturePool* tp = document.getOrCreateTexturePool();
                osg::StateSet* textureStateSet = tp->get(_appearance->texturePatternIndex);
                if (textureStateSet)
                {
                    // Merge face stateset with texture stateset
                    osg::StateSet* stateset = _lpn->getOrCreateStateSet();
                    stateset->merge(*textureStateSet);
                }
            }
        }

        // Add to parent
        if (_parent.valid())
            _parent->addChild(*_lpn);

    }
};

REGISTER_FLTRECORD(IndexedLightPoint, INDEXED_LIGHT_POINT_OP)



/** LightPointSystem
*/
class LightPointSystem : public PrimaryRecord
{
    float32 _intensity;
    int32 _animationState;
    int32  _flags;

    osg::ref_ptr<osgSim::MultiSwitch> _switch;
    osg::ref_ptr<osgSim::LightPointSystem> _lps;

public:

    LightPointSystem():
        _intensity(1.0f),
        _animationState(0),
        _flags(0)
    {}

    META_Record(LightPointSystem)
    META_addChild(_switch)

protected:

    virtual ~LightPointSystem() {}

    virtual void readRecord(RecordInputStream& in, Document& document)
    {
        std::string id = in.readString(8);

        _intensity = in.readFloat32();
        _animationState = in.readInt32(0);
        _flags = in.readInt32(0);

        _switch = new osgSim::MultiSwitch;
        _lps = new osgSim::LightPointSystem;

        _switch->setName(id);
        _lps->setName(id);

        // Mark the switch, so that the writer writes it back as a light point system
        if (document.getPreserveLightPointAttrsAsUserData())
        {
            _switch->setUserValue(lpuv::LIGHT_POINT_SYSTEM, true);
            _switch->setUserValue(lpuv::LIGHT_POINT_SYSTEM_FLAGS, (unsigned int)_flags);
        }
        _lps->setIntensity(_intensity);

        switch (_animationState)
        {
            // Note that OpenFlight 15.8 spec says 0 means on and 1 means off.
            // However, if animation is set on in Creator, it stores a 1, and
            // a zero is stored for off! So, for now, we ignore the spec...
            case 0:
                _lps->setAnimationState( osgSim::LightPointSystem::ANIMATION_OFF );
                break;
            default:
            case 1:
                _lps->setAnimationState( osgSim::LightPointSystem::ANIMATION_ON );
                break;
            case 2:
                _lps->setAnimationState( osgSim::LightPointSystem::ANIMATION_RANDOM );
                break;
        }

        if (_parent.valid())
            _parent->addChild(*((osg::Group*)_switch.get()));
    }

    virtual void dispose(Document& /*document*/)
    {
        if (!_switch.valid()) return;

        // Insert transform(s)
        if (_matrix.valid())
        {
            insertMatrixTransform(*_switch,*_matrix,_numberOfReplications);
        }

        // Set default sets: 0 for all off, 1 for all on
        _switch->setAllChildrenOff( 0 );
        _switch->setAllChildrenOn( 1 );

        // set initial on/off state
        unsigned int initialSet = ( (_flags & 0x80000000) != 0 ) ? 1 : 0;
        _switch->setActiveSwitchSet( initialSet );

        AssignLightPointSystem assign(_lps.get());
        _switch->accept(assign);
    }
};

REGISTER_FLTRECORD(LightPointSystem, LIGHT_POINT_SYSTEM_OP)
