#pragma once
/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "visbasemod.h"

#include "factory.h"
#include "positionlist.h"
#include "threadlock.h"
#include "visdata.h"
#include "viscoord.h"


namespace visBase
{

mExpClass(visBase) TextureCoords : public DataObject
{
public:
				mCreateDataObj(TextureCoords);
				mDefineFactoryInClass(TextureCoords,factory);

    void			copyFrom(const TextureCoords&);
    int				size(bool includedeleted=false) const;
    void			setCoord(int idx,const Coord3&);
    void			setCoord(int idx,const Coord&);
    int				addCoord(const Coord3&);
    int				addCoord(const Coord&);
    Coord3			getCoord(int) const;
    void			setPositions(const Coord*,int sz,int start);
    void			clear();
    int				nextID(int previd) const;
    void			removeCoord(int);
    bool			isEmpty() const { return size()==0; }

protected:
				~TextureCoords();

    int				searchFreeIdx();
    void			setPosWithoutLock(int,const Coord&);
				/*!< Object should be locked when calling */
    bool			isFreeIdx(int) const;
				/*!< Object should be locked when calling */

    // The backend's array. The object is locked when these are called.
    virtual int			arraySize() const			= 0;
    virtual void		resizeArray(int)			= 0;
    virtual void		clearArray()				= 0;
    virtual void		pushArray(const Coord&)			= 0;
    virtual void		setArrayCoord(int,const Coord&)		= 0;
    virtual Coord		getArrayCoord(int) const		= 0;
    virtual void		popArray()				= 0;
    virtual void		copyArrayFrom(const TextureCoords&)	= 0;

    int				lastsearchedidx_ = -1;
    int				nrfreecoords_	= 0;

    mutable Threads::Lock	lock_;
};


mExpClass(visBase) TextureCoordListAdapter : public Coord3List
{
public:
			TextureCoordListAdapter(TextureCoords&);

    int			nextID(int previd) const override;
    Coord3		get(int id) const override;
    bool		isDefined(int id) const override;
    void		set(int id,const Coord3&) override;
    int			add(const Coord3&) override;
    void		remove(int id) override;
    int			size() const override { return texturecoords_->size(); }
    void		addValue(int,const Coord3&) override;
    void		remove(const TypeSet<int>&) override;
    TextureCoords*	getTextureCoords() { return texturecoords_.ptr(); }

protected:
			~TextureCoordListAdapter();

    RefMan<TextureCoords> texturecoords_;
};

} // namespace visBase
