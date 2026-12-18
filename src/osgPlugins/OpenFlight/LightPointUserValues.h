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

#ifndef FLT_LIGHTPOINTUSERVALUES_H
#define FLT_LIGHTPOINTUSERVALUES_H 1

// User values the reader stores on osgSim::LightPointNode (and on the osgSim::MultiSwitch of a
// light point system) for the OpenFlight fields that osgSim has no place for, so that the writer
// can write them back unchanged (e.g. visibility flags, display mode, fading and fog settings).
namespace flt {
namespace lpuv {

// Light point (inline record, or appearance and animation palette entries of an indexed one)
const char* const SURFACE_MATERIAL = "<UA:LP:SurfaceMaterial>";                 // int
const char* const FEATURE_ID = "<UA:LP:FeatureID>";                             // int
const char* const DISPLAY_MODE = "<UA:LP:DisplayMode>";                         // int
const char* const BACK_INTENSITY = "<UA:LP:BackIntensity>";                     // float
const char* const MIN_DEFOCUS = "<UA:LP:MinDefocus>";                           // float
const char* const MAX_DEFOCUS = "<UA:LP:MaxDefocus>";                           // float
const char* const FADING_MODE = "<UA:LP:FadingMode>";                           // int
const char* const FOG_PUNCH_MODE = "<UA:LP:FogPunchMode>";                      // int
const char* const DIRECTIONAL_MODE = "<UA:LP:DirectionalMode>";                 // int
const char* const RANGE_MODE = "<UA:LP:RangeMode>";                             // int
const char* const TRANSPARENT_FALLOFF_PIXEL_SIZE = "<UA:LP:TransparentFalloffPixelSize>"; // float
const char* const TRANSPARENT_FALLOFF_EXPONENT = "<UA:LP:TransparentFalloffExponent>";    // float
const char* const TRANSPARENT_FALLOFF_SCALAR = "<UA:LP:TransparentFalloffScalar>";        // float
const char* const TRANSPARENT_FALLOFF_CLAMP = "<UA:LP:TransparentFalloffClamp>";          // float
const char* const FOG_SCALAR = "<UA:LP:FogScalar>";                             // float
const char* const FOG_INTENSITY = "<UA:LP:FogIntensity>";                       // float
const char* const SIZE_DIFFERENCE_THRESHOLD = "<UA:LP:SizeDifferenceThreshold>"; // float
const char* const DIRECTIONALITY = "<UA:LP:Directionality>";                    // int
const char* const HORIZONTAL_LOBE_ANGLE = "<UA:LP:HorizontalLobeAngle>";        // float, degrees
const char* const VERTICAL_LOBE_ANGLE = "<UA:LP:VerticalLobeAngle>";            // float, degrees
const char* const LOBE_ROLL_ANGLE = "<UA:LP:LobeRollAngle>";                    // float, degrees
const char* const DIRECTIONAL_FALLOFF_EXPONENT = "<UA:LP:DirectionalFalloffExponent>";   // float
const char* const DIRECTIONAL_AMBIENT_INTENSITY = "<UA:LP:DirectionalAmbientIntensity>"; // float
const char* const ANIMATION_PERIOD = "<UA:LP:AnimationPeriod>";                 // float, seconds
const char* const ANIMATION_PHASE_DELAY = "<UA:LP:AnimationPhaseDelay>";        // float, seconds
const char* const ANIMATION_ENABLED_PERIOD = "<UA:LP:AnimationEnabledPeriod>";  // float, seconds
const char* const SIGNIFICANCE = "<UA:LP:Significance>";                        // float
const char* const DRAW_ORDER = "<UA:LP:DrawOrder>";                             // int
const char* const FLAGS = "<UA:LP:Flags>";                                      // unsigned int
const char* const ANIMATION_AXIS = "<UA:LP:AnimationAxis>";                     // osg::Vec3f

// Light point system (on the osgSim::MultiSwitch the reader creates for it)
const char* const LIGHT_POINT_SYSTEM = "<UA:LPS>";                              // bool
const char* const LIGHT_POINT_SYSTEM_FLAGS = "<UA:LPS:Flags>";                  // unsigned int

} // end namespace lpuv
} // end namespace flt

#endif
