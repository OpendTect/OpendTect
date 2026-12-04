/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "vsgmaterial.h"


visBase::VSGMaterial::VSGMaterial()
    : Material()
    , VSGNodeState()
{}


visBase::VSGMaterial::~VSGMaterial()
{}


vsg::PhongMaterial visBase::VSGMaterial::getPhongMaterial( ColorMode mode ) const
{
    const OD::Color col = getColor();
    const float alpha = 1.f - getTransparency();
    const auto channel = [col, alpha]( float fac )
    {
	return vsg::vec4( col.r()*fac/255.f, col.g()*fac/255.f,
			  col.b()*fac/255.f, alpha );
    };

    const float ambience = mode==ColorMode::Ambient ? 1.f : getAmbience();
    const float diffuse = mode==ColorMode::Diffuse ? 1.f : getDiffIntensity();
    const float specular = mode==ColorMode::Specular ? 1.f
						     : getSpecIntensity();
    const float emissive = mode==ColorMode::Emission ? 1.f
						     : getEmmIntensity();

    vsg::PhongMaterial phong;
    phong.ambient = channel( ambience );
    phong.diffuse = channel( diffuse );
    phong.specular = channel( specular );
    phong.emissive = channel( emissive );
    phong.shininess = getShininess() * 128.f;
    return phong;
}