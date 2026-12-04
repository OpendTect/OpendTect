#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "visbackend.h"
#include "visdata.h"
#include "vistexturechannels.h"

namespace ColTab { class Sequence; }
namespace osgGeo { class ColorSequence; }
namespace osg { class Image; }

namespace visBase
{

/*!
Interface for classes that can take one or more texture channels in an
TextureChannels class and convert them to RGBA textures in OpenGL, optionally
with shaders. There should always be a non-shading way to fall back on.
*/

mExpClass(visBase) TextureChannel2RGBA : public DataObject
{ mODTextTranslationClass(TextureChannel2RGBA);
public:
    const char*		backendKey() const override
			{ return sKeyOSGBackend(); }

    virtual RefMan<MappedTextureDataSet> createMappedDataSet() const;

    virtual void		setChannels(TextureChannels*);
    virtual void		notifyChannelChange()			{}
    virtual void		notifyChannelInsert(int ch)		{}
    virtual void		notifyChannelRemove(int ch)		{}

    virtual const osg::Image*	createRGBA() const;
				/*!<Fill the image with the output, using
				    current settings. */

    virtual bool		canSetSequence() const	{ return false; }
    virtual void		setSequence(int,const ColTab::Sequence&)      {}
    virtual const ColTab::Sequence* getSequence(int) const { return nullptr; }

    virtual void		swapChannels(int ch0,int ch1)	{}
    virtual void		setEnabled(int ch,bool yn)	{}
    virtual bool		isEnabled(int ch) const		{ return true; }

    virtual bool		canUseShading() const;
    virtual void		allowShading(bool);
    virtual bool		usesShading() const;

    virtual int			maxNrChannels() const		= 0;
    virtual int			minNrChannels() const		{ return 1; }
    virtual void		getChannelName(int,uiString&) const;

    int				getTexturePixelSizeInBits() const;
    const unsigned char*	getTextureData() const;
    int				getTextureWidth() const;
    int				getTextureHeight() const;

protected:
				explicit TextureChannel2RGBA(const char*);
				~TextureChannel2RGBA();

    WeakPtr<TextureChannels>	channels_;
    osgGeo::LayeredTexture*	laytex_ = nullptr;
};


/*!A destination where the texturechannels can put the mapped data. The class
   instantiation is provided by the TextureChannel2RGBA. */

mExpClass(visBase) MappedTextureDataSet : public DataObject
{
protected:
				explicit MappedTextureDataSet(const char*);
public:
    const char*		backendKey() const override
			{ return sKeyOSGBackend(); }

    virtual int		nrChannels() const			= 0;
    virtual bool	addChannel()				= 0;
    virtual bool	enableNotify(bool)			= 0;
			//!<\returns previous status
    virtual void	touch()					= 0;
    virtual void	setNrChannels(int)			= 0;
};



/*! Implementation of TextureChannel2RGBA that takes a ColorSequence for each
channel and blends it into an RGBA image. */


mExpClass(visBase) ColTabTextureChannel2RGBA : public TextureChannel2RGBA
{
public:
				mCreateDataObj(ColTabTextureChannel2RGBA);

    void			swapChannels(int ch0,int ch1) override;

    bool			canSetSequence() const	override { return true;}
    void			setSequence(int ch,
					    const ColTab::Sequence&) override;
    const ColTab::Sequence*	getSequence(int ch) const override;

    void			setEnabled(int ch,bool yn) override;
    bool			isEnabled(int ch) const override;

    void			setTransparency(int ch,unsigned char yn);
    unsigned char		getTransparency(int ch) const;

    int				maxNrChannels() const override;

protected:
				~ColTabTextureChannel2RGBA();

    void			notifyChannelInsert(int ch) override;
    void			notifyChannelRemove(int ch) override;

    void			adjustNrChannels();
    void			setChannels(TextureChannels*) override;


    void			update();
    void			getColors(int channel,
					  TypeSet<unsigned char>&) const;

    ObjectSet<ColTab::Sequence> coltabs_;
    BoolTypeSet			enabled_;
    TypeSet<unsigned char>	opacity_;

    ObjectSet<osgGeo::ColorSequence>	osgcolsequences_;
    ObjectSet<TypeSet<unsigned char> >	osgcolseqarrays_;
};

} // namespace visBase
