#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "color.h"
#include "factory.h"
#include "notify.h"
#include "visnodestate.h"
#include "uistring.h"

class IOPar;

namespace visBase
{

/*!\brief Surface material. Create with the backend key. OSGMaterial and
    VSGMaterial are the implementations.
*/

mExpClass(visBase) Material : public virtual NodeState
{ mODTextTranslationClass(Material);
public:

    static RefMan<Material>	create(const char* backendkey);
				mDefineFactoryInClass(Material,factory)

    Notifier<Material>		change;

    virtual void	setFrom(const Material&,bool trigger=false);
    void		setPropertiesFrom(const Material&,bool trigger=false);
			/*!< set materials by input material's properties */
    void		setColors(const TypeSet<OD::Color>&,
				  bool trigger=true);
			/*!< set material's od colors by input colors. */

    enum class ColorMode	{ Ambient, Diffuse, Specular, Emission, Off };

    void		setColorMode(ColorMode);
    ColorMode		getColorMode() const;

    virtual void	setColor(const OD::Color&,int idx=-1,bool trigger=true);
			/*!< set material's od colors by input colors.
			     using setColors() to instead of this calling
			     if having to setColor many times. */
    virtual OD::Color	getColor(int matnr=0) const;
    virtual void	removeColor(int idx);

    void		setDiffIntensity(float);
			/*!< Should be between 0 and 1 */
    float		getDiffIntensity() const;

    void		setAmbience(float);
			/*!< Should be between 0 and 1 */
    float		getAmbience() const;

    void		setSpecIntensity(float);
			/*!< Should be between 0 and 1 */
    float		getSpecIntensity() const;

    void		setEmmIntensity(float);
			/*!< Should be between 0 and 1 */
    float		getEmmIntensity() const;

    void		setShininess(float);
			/*!< Should be between 0 and 1 */
    float		getShininess() const;

    virtual void	setTransparency(float,int idx=0,bool updt=false);
			/*!< Should be between 0 and 1 */
    virtual void	setAllTransparencies(float);
			/*!< Should be between 0 and 1 */
    void		setTransparencies(float,const Interval<int>& range);
    virtual float	getTransparency(int idx=0) const;
    void		rescaleTransparency(float bendpower);

    int			usePar(const IOPar&);
    void		fillPar(IOPar&) const;

    virtual int	nrOfMaterial() const;
    virtual void	clear();
    virtual const TypeSet<OD::Color> getColors();

    void		setColorBindType(unsigned int);

protected:
			Material();
			~Material();

    virtual void	updateMaterial()			{}
    float		getRescaledTransparency() const;

    OD::Color		color_;
    ColorMode		colormode_			= ColorMode::Off;
    float		ambience_			= 0.8f;
    float		specularintensity_		= 0.f;
    float		emmissiveintensity_		= 0.f;
    float		shininess_			= 0.f;
    float		diffuseintensity_		= 0.8f;
    unsigned int	colorbindtype_			= 1;
    mutable Threads::Lock lock_;
    float		transparencybendpower_		= 1.f;

private:
			mOD_DisableCopy(Material)
};

} // namespace visBase
