#pragma once
/*+
________________________________________________________________________________

 Copyright:  (C) 2022 dGB Beheer B.V.

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program. If not, see <https://www.gnu.org/licenses/>.
________________________________________________________________________________

-*/
#include "odbindmod.h"

#include "refcount.h"
#include "welldata.h"
#include "wellman.h"

#include "odbind.h"
#include "odsurvey_object.h"

namespace Well{
    class Track;
}

class ODSurvey;

class odWell : public odSurveyObject
{
public:
    enum SampleMode { Upscale, Sample };
    enum ZMode { MD, TVD, TVDSS, TWT };
    odWell( const odSurvey& thesurvey, const char* name );
    odWell( const odSurvey& thesurvey, const char* name,
	    double surfacecoord_x, double surfacecoord_y,
	    float kbelev, float td, bool overwrite );

    const Well::Data*	wd() const;

    BufferStringSet*	getLogNames() const;
    void		getLogInfo(OD::JSON::Array&,
				   const BufferStringSet&) const;
    BufferStringSet*	getMarkerNames() const;
    void		getMarkerInfo(OD::JSON::Array&,
				      const BufferStringSet&) const;

    void		getTrack(hAllocator);
    BufferStringSet*	getD2TModelNames(bool checkshot=false) const;
    int			getActiveD2TModelIndex(bool checkshot=false) const;
    void		getD2TModel(hAllocator, bool checkshot=false,
				    const char* name=nullptr, int index=-1);

    void		getLogs(hAllocator, const BufferStringSet&,
				OD::JSON::Object&,
				float zstep=0.5, SampleMode samplemode=Upscale);
    void		getLog(hAllocator, const char* lognm,
			       OD::JSON::Object&);

    void		putLog(const char* lognm, const float* dah,
			       const float* logdata, uint32_t size,
			       const char* uom=nullptr,
			       const char* mnem=nullptr, bool overwrite=false);
    void		putMarkers(const BufferStringSet& markernms,
				   const float* dah,
				   const BufferStringSet& colors,
				   bool overwrite=false);
    void		putTrack(const float* dah, const float* tvdss,
				 const double* x, const double* y,
				 uint32_t size);
    void		putD2TModel(const float* dah, const float* twt,
				    uint32_t size);
    void		putInfo(const char* uwid, const char* oper,
				const char* field, const char* county,
				const char* state, const char* province,
				const char* country, const float* groundelev);

    void		getInfo(OD::JSON::Object&) const override;
    void		getFeature(OD::JSON::Object&,
				   bool towgs=true) const override;
    void		getPoints(OD::JSON::Array&, bool) const override;

    static const char*	translatorGrp()		{ return "Well"; }
    static BufferStringSet*	getCommonMarkerNames(const odSurvey& suvey,
						     const BufferStringSet&);
    static BufferStringSet*	getCommonLogNames(const odSurvey& suvey,
						  const BufferStringSet&);

protected:
    RefMan<Well::Data>	wd_;

};

mDeclareBaseBindings(Well, well)
mDeclareRemoveBindings(Well, well)

mExternC(ODBind) hWell	well_newout(hSurvey, const char* name,
				    double x, double y,
				    float kbelev, float td, bool overwrite);
mExternC(ODBind) hStringSet	well_lognames(hWell);
mExternC(ODBind) const char*	well_loginfo(hWell, const hStringSet);
mExternC(ODBind) hStringSet	well_markernames(hWell);
mExternC(ODBind) const char*	well_markerinfo(hWell, const hStringSet);
mExternC(ODBind) void		well_gettrack(hWell, hAllocator);
mExternC(ODBind) hStringSet	well_d2tmodelnames(hWell, bool checkshot);
mExternC(ODBind) int		well_actived2tmodel(hWell, bool checkshot);
mExternC(ODBind) void		well_getd2tmodel(hWell, hAllocator,
						 bool checkshot,
						 const char* name, int index);
mExternC(ODBind) const char*	well_getlogs(hWell, hAllocator,
					     const hStringSet, float zstep,
					     bool upscale);
mExternC(ODBind) const char*	well_getlog(hWell, hAllocator,
					    const char* lognm);
mExternC(ODBind) void		well_putlog(hWell, const char* lognm,
					    const float* dah,
					    const float* logdata,
					    uint32_t sz, const char* uom,
					    const char* mnem, bool overwrite);
mExternC(ODBind) bool		well_deletelogs(hWell, const hStringSet);
mExternC(ODBind) void		well_putmarkers(hWell, const hStringSet,
						const float* dah,
						const hStringSet colors,
						bool overwrite);
mExternC(ODBind) bool		well_deletemarkers(hWell, const hStringSet);
mExternC(ODBind) void		well_puttrack(hWell, const float* dah,
					      const float* tvdss,
					      const double* x, const double* y,
					      uint32_t sz);
mExternC(ODBind) void		well_putd2tmodel(hWell, const float* dah,
						 const float* twt, uint32_t sz);
mExternC(ODBind) void		well_putinfo(hWell, const char* uwid,
					     const char* oper,
					     const char* field,
					     const char* county,
					     const char* state,
					     const char* province,
					     const char* country,
					     const float* groundelev);
mExternC(ODBind) void		well_tvd(hWell, const float dah, float* tvd);
mExternC(ODBind) void		well_tvdss(hWell, const float dah,
					   float* tvdss);
mExternC(ODBind) hStringSet	well_commonlognames(hSurvey, const hStringSet);
mExternC(ODBind) hStringSet	well_commonmarkernames(hSurvey,
						       const hStringSet);


