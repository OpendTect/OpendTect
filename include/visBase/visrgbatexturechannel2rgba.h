#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "vistexturechannel2rgba.h"


namespace visBase
{

/*!Converts texture channels with RGBA information to ... RGBA.
Does also handle enable/disable of the channels. */


mExpClass(visBase) RGBATextureChannel2RGBA : public TextureChannel2RGBA
{
public:
				mCreateBackendDataObj(RGBATextureChannel2RGBA);

    const ColTab::Sequence*	getSequence(int ch) const override;
    void			getChannelName(int,uiString&) const override;

    void			swapChannels(int ch0,int ch1) override;

    void			setEnabled(int ch,bool yn) override;
    bool			isEnabled(int ch) const override;

    void			setTransparency(unsigned char);
    unsigned char		getTransparency() const;

    virtual void		applyUndefPerChannel(bool)		= 0;
    virtual bool		isUndefPerChannel() const		= 0;

    int				maxNrChannels() const override	{ return 4; }
    int				minNrChannels() const override	{ return 4; }

protected:
				~RGBATextureChannel2RGBA();

    virtual void		turnChannelOn(int channel,bool yn)	= 0;
    virtual void		applyProcessOpacity(unsigned char)	= 0;
    virtual void		swapProcessLayers(int ch0,int ch1)	= 0;

    BoolTypeSet			enabled_;
    unsigned char		proctransparency_ = 0;

    static ArrPtrMan<ColTab::Sequence>	sequences_;
};

} // namespace visBase
