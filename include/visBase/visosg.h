#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

/*! Definition of macros used to make osg-life easier */

#include "visbasemod.h"

class Coord3;

namespace osg { class Vec3f; class Array; class Referenced; }


#define mGetOsgArrPtr(tp,ptr) sCast(tp,ptr->getDataPointer())
#define mGetOsgVec2Arr(ptr) sCast(osg::Vec2Array*,ptr)
#define mGetOsgVec3Arr(ptr) sCast(osg::Vec3Array*,ptr)
#define mGetOsgVec4Arr(ptr) sCast(osg::Vec4Array*,ptr)

#if defined(visOSG_EXPORTS) || defined(uiOSG_EXPORTS)
// OpenSceneGraph headers for the OSG plugins. visBase does not include them.
// What is declared here is implemented in visOSG (osg.cc).
#include "visosgmod.h"
#include <osg/Vec3>
#include <osg/Vec3d>
#include <position.h>
#include <osg/Vec4>
#include <osg/Vec4d>
#include <osg/Node>
#include <color.h>
#include <convert.h>

namespace visBase
{
    mGlobal(visOSG) void refOsgPtr(const osg::Referenced*);
    mGlobal(visOSG) void unRefOsgPtr(osg::Referenced*);

    template <class T> inline
    void unRefAndNullOsgPtr( T*& ptr )
    {
	unRefOsgPtr( static_cast<osg::Referenced*>( ptr ) );
	ptr = nullptr;
    }

    mDeprecated("Use unRefAndNullOsgPtr")
    void unRefAndZeroOsgPtr(osg::Referenced*);
}



namespace Conv
{
    template <>
    inline void set( Coord3& _to, const osg::Vec3f& v )
    { _to.x_ = v[0]; _to.y_=v[1]; _to.z_=v[2]; }

    template <>
    inline void set( osg::Vec3f& _to, const Coord3& v )
    { _to.set( (float) v.x_, (float) v.y_, (float) v.z_ ); }

    template <>
    inline void set( Coord& _to, const osg::Vec2f& v )
    { _to.x_ = v[0]; _to.y_=v[1]; }

    template <>
    inline void set( osg::Vec2f& _to, const Coord& v )
    { _to.set( (float) v.x_, (float) v.y_ ); }

    template <>
    inline void set( Coord3& _to, const osg::Vec3d& v )
    { _to.x_ = v[0]; _to.y_=v[1]; _to.z_=v[2]; }

    template <>
    inline void set( osg::Vec3d& _to, const Coord3& v )
    { _to.set(  v.x_, v.y_, v.z_ ); }

#define mIsOsgVec3Def( pos ) \
( pos[0]<mUdf(float) && pos[1]<mUdf(float) && pos[2]<mUdf(float) )

#define mODColVal(val)   ( val<=0.0 ? 0  : val>=1.0 ? 255  : mNINT32(255*val) )
#define mOsgColValF(val) ( val<=0 ? 0.0f : val>=255 ? 1.0f : float(val)/255   )
#define mOsgColValD(val) ( val<=0 ? 0.0  : val>=255 ? 1.0  : double(val)/255  )

    template <>
    inline void set( OD::Color& _to, const osg::Vec4f& col )
    { _to.set( mODColVal(col[0]), mODColVal(col[1]),
	       mODColVal(col[2]), 255-mODColVal(col[3]) ); }

    template <>
    inline void set( osg::Vec4f& _to, const OD::Color& col )
    { _to.set( mOsgColValF(col.r()), mOsgColValF(col.g()),
	       mOsgColValF(col.b()), 1.0f-mOsgColValF(col.t()) ); }

    template <>
    inline void set( OD::Color& _to, const osg::Vec4d& col )
    { _to.set( mODColVal(col[0]), mODColVal(col[1]),
	       mODColVal(col[2]), 255-mODColVal(col[3]) ); }

    template <>
    inline void set( osg::Vec4d& _to, const OD::Color& col )
    { _to.set( mOsgColValD(col.r()), mOsgColValD(col.g()),
	       mOsgColValD(col.b()), 1.0-mOsgColValD(col.t()) ); }

} // namespace conv


namespace Values
{
    template<>
    class Undef<osg::Vec3f>
    {
    public:
	static void		setUdf( osg::Vec3f& i )	{}
    };

    template<>
    class Undef<osg::Vec3d>
    {
    public:
	static void		setUdf( osg::Vec3d& i )	{}
    };

    template<>
    class Undef<osg::Vec2f>
    {
    public:
	static void		setUdf( osg::Vec2f& i )	{}
    };

    template<>
    class Undef<osg::Vec2d>
    {
    public:
	static void		setUdf( osg::Vec2d& i )	{}
    };


    template<>
    class Undef<osg::Vec4f>
    {
    public:
	static void		setUdf( osg::Vec4f& i )	{}
    };

    template<>
    class Undef<osg::Vec4d>
    {
    public:
	static void		setUdf( osg::Vec4d& i )	{}
    };

} // namespace Values


/*! The OneFrameCullDisabler may be used to break an OpenSceneGraph
    chicken-and-egg problem that occurs when computing the initial
    bounding box of a screen-sized object (see e.g. code comments at
    osgText::TextBase::computeBound()). The initial underestimation
    of its scale can make it become a victim of small feature culling
    for as long as the user does not extremely zoom in on it. */

mExpClass(visOSG) OneFrameCullDisabler : public osg::NodeCallback
{
public:
			OneFrameCullDisabler(osg::Node*);
			~OneFrameCullDisabler();

    void		operator()(osg::Node*,osg::NodeVisitor*) override;
};

#define mAttachOneFrameCullDisabler( osgnode ) \
    osg::ref_ptr<OneFrameCullDisabler> oneframeculldisablerof##osgnode = \
				       new OneFrameCullDisabler( osgnode );


#endif
