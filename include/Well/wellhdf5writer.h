#pragma once

/*+
________________________________________________________________________

 (C) dGB Beheer B.V.; (LICENSE) http://opendtect.org/OpendTect_license.txt
 Author:	Bert
 Date:		Aug 2003
________________________________________________________________________


-*/

#include "wellwriteaccess.h"
#include "wellhdf5reader.h"
#include "hdf5writer.h"
#include "undefval.h"


namespace Well
{

/*!\brief Writes Well::Data to HDF5 file */

mExpClass(Well) HDF5Writer : public WriteAccess
			   , public HDF5Access
{ mODTextTranslationClass(Well::HDF5Writer)
public:

			HDF5Writer(const IOObj&,const Data&,uiString& errmsg);
			HDF5Writer(const char* fnm,const Data&,uiString&);
			~HDF5Writer();

    HDF5::Reader*	createCoupledHDFReader() const;
    static bool		useHDF5(const IOObj&,uiString&);
    static bool		convSubgrpNamesToIndexes( const BufferStringSet&,
						  TypeSet<int>&, bool =false);

private:
    bool		isFunctional() const override;
    bool		canRenameLogs() const override		{ return true; }
    bool		canWriteInParallel() const override;
    bool		needsInfoAndTrackCombined() const override
			{ return false; }
    bool		canRemoveIndividualLogs() const override
			{ return true; }

    bool		put() const override;
    bool		putInfo() const override;
    bool		putTrack() const override;
    bool		putCSMdl() const override;
    bool		putD2T() const override;
    bool		putMarkers() const override;
    bool		putLogs() const override;
    bool		putLog(const Log&) const override;
    bool		putDefLogs() const override;
    bool		putDispProps() const override;
    bool		renameLog(const char* oldnm,
				  const char* newnm) override;
    bool		removeLogs(const BufferStringSet&) const override;

    const uiString&	errMsg() const override		{ return errmsg_; }

    PtrMan<HDF5::Writer>	wrr_;
    BufferString		filename_;
    uiString&			errmsg_;

    void		init(const char*,bool* nmchg=nullptr);
    bool		initGroups();
    void		putDepthUnit(IOPar&) const;
    bool		doPutD2T(bool) const;
    bool		ensureFileOpen() const;
    void		ensureCorrectDSSize(const HDF5::DataSetKey&,int,int,
					    uiRetVal&) const;
    int			getLogIndex(const char* lognm ) const;
    bool		fillLogCache() const;
    void		invalidateLogCache() const;
    bool		setLogAttribs(const HDF5::DataSetKey&,const Log*) const;

    bool		setLastLogIndex(int) const;
    int			getLastLogIndex() const;

    // Cache of the logs in the file, to avoid re-reading it for every log
    mutable bool		logcacheok_	= false;
    mutable BufferStringSet	cachedlognms_;
    mutable TypeSet<int>	cachedlogidxs_;
    mutable int			cachedlastidx_	= mUdf(int);
};

} // namespace Well
