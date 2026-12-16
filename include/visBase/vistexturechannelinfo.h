#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2026 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "coord.h"
#include "vistexturechannels.h"

namespace visBase
{

/*!
One channel of a TextureChannels: sizes, versions, colortable mapping and the
mapped bytes. Each backend derives from it to keep the channel's texture
storage and to hand the mapped bytes to it. Only TextureChannels and the
backends use this header.
*/

mExpClass(visBase) ChannelInfo : public CallBacker
{
public:
				ChannelInfo(TextureChannels&);
    virtual			~ChannelInfo();

    void			setSize(int,int,int);
    int				getSize(unsigned char dim) const;

    void			setOrigin(const Coord& origin);
    const Coord&		getOrigin() const;
    void			setScale(const Coord& scale);
    const Coord&		getScale() const;

    od_int64			nrElements(bool percomponent) const;
    int				nrComponents() const { return nrcomponents_; }

    void			setColTabMapperSetup(const ColTab::MapperSetup&);
    const ColTab::MapperSetup&	getColTabMapperSetup(int version) const;
    const ColTab::Mapper&	getColTabMapper(int version) const;
    bool			reMapData(bool dontreclip,TaskRunner*);
    const TypeSet<float>&	getHistogram() const	{ return histogram_; }

    void			setNrVersions(int);
    int				nrVersions() const;

    bool			setUnMappedData(int version,
						const ValueSeries<float>*,
						OD::PtrPolicy,TaskRunner*,
						bool skipclip);
    bool			setMappedData(int version,unsigned char*,
					      OD::PtrPolicy);

    int				getCurrentVersion() const;
    void			setCurrentVersion(int);

    bool			isCurrentDataPremapped() const;

protected:

    friend class		TextureChannels;

    void			removeCaches();
    void			clipData(int version,TaskRunner*);
				//!<If version==-1, all versions will be clipped
    bool			mapData(int version,TaskRunner*);

				// Backend: the channel's texture storage
    virtual void		initComponents()			= 0;
				//!<Called once the channel is in the set
    virtual void		setNrComponents(int)			= 0;
    virtual void		removeComponents()			= 0;
    virtual void		removeImages()				= 0;
    virtual void		handOver(bool freezeifnodata)		= 0;
				//!<Give the current version's bytes to storage

    ObjectSet<unsigned char>			mappeddata_;
    BoolTypeSet					ownsmappeddata_;
    ObjectSet<const ValueSeries<float> >	unmappeddata_;
    BoolTypeSet					ownsunmappeddata_;
    ObjectSet<ColTab::Mapper>			mappers_;
    int						currentversion_ = 0;
    TextureChannels&				texturechannels_;
    TypeSet<float>				histogram_;
    int						size_[3];
    Coord					origin_;
    Coord					scale_;
    int						nrcomponents_ = 0;
};

} // namespace visBase
