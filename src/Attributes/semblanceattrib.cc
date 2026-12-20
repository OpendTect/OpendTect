/*+
________________________________________________________________________

 Copyright:	(C) 1995-2022 dGB Beheer B.V.
 License:	https://dgbes.com/licensing
________________________________________________________________________

-*/

#include "semblanceattrib.h"

#include "attribdataholder.h"
#include "attribdesc.h"
#include "attribdescset.h"
#include "attribfactory.h"
#include "attribparam.h"
#include "attribsteering.h"
#include "genericnumer.h"
#include "varlenarray.h"

#define mExtensionNone		0
#define mExtensionRot90		1
#define mExtensionRot180	2
#define mExtensionCube		3
#define mExtensionCross		4
#define mExtensionAllDir	5
#define mExtensionDiagonal	6

namespace Attrib
{

mAttrDefCreateInstance(Semblance)

void Semblance::initClass()
{
    mAttrStartInitClassWithUpdate

    ZGateParam* gate = new ZGateParam( gateStr() );
    gate->setLimits( Interval<float>(-1000,1000) );
    gate->setDefaultValue( Interval<float>(-28, 28) );
    desc->addParam( gate );

    BinIDParam* pos0 = new BinIDParam( pos0Str() );
    pos0->setDefaultValue( BinID(0,1) );
    desc->addParam( pos0 );

    BinIDParam* pos1 = new BinIDParam( pos1Str() );
    pos1->setDefaultValue( BinID(0,-1) );
    desc->addParam( pos1 );

    BinIDParam* stepout = new BinIDParam( stepoutStr() );
    stepout->setDefaultValue( BinID(1,1) );
    desc->addParam( stepout );

    //Note: Ordering must be the same as numbering!
    EnumParam* extension = new EnumParam( extensionStr() );
    extension->addEnum( extensionTypeStr(mExtensionNone) );
    extension->addEnum( extensionTypeStr(mExtensionRot90) );
    extension->addEnum( extensionTypeStr(mExtensionRot180) );
    extension->addEnum( extensionTypeStr(mExtensionCube) );
    extension->addEnum( extensionTypeStr(mExtensionCross) );
    extension->addEnum( extensionTypeStr(mExtensionAllDir) );
    extension->addEnum( extensionTypeStr(mExtensionDiagonal) );
    extension->setDefaultValue( mExtensionCross );
    desc->addParam( extension );

    BoolParam* steering = new BoolParam( steeringStr() );
    steering->setDefaultValue( true );
    desc->addParam( steering );

    desc->addInput( InputSpec("Input data",true) );
    desc->addOutputDataType( Seis::UnknowData );

    InputSpec steeringspec( "Steering data", false );
    steeringspec.issteering_ = true;
    desc->addInput( steeringspec );

    mAttrEndInitClass
}


void Semblance::updateDesc( Desc& desc )
{
    BufferString extstr = desc.getValParam(extensionStr())->getStringValue();
    const bool usestep = extstr == extensionTypeStr( mExtensionCube )
			|| extstr == extensionTypeStr( mExtensionCross )
			|| extstr == extensionTypeStr( mExtensionAllDir )
			|| extstr == extensionTypeStr( mExtensionDiagonal );
    desc.setParamEnabled( pos0Str(), !usestep );
    desc.setParamEnabled( pos1Str(), !usestep );
    desc.setParamEnabled( stepoutStr(), usestep );

    desc.inputSpec(1).enabled_ =
	desc.getValParam( steeringStr() )->getBoolValue();
}


const char* Semblance::extensionTypeStr( int type )
{
    if ( type==mExtensionNone ) return "None";
    if ( type==mExtensionRot90 ) return "90";
    if ( type==mExtensionRot180 ) return "180";
    if ( type==mExtensionCube ) return "Cube";
    if ( type==mExtensionCross ) return "Cross";
    if ( type==mExtensionAllDir ) return "AllDir";
    return "Diagonal";
}


Semblance::Semblance( Desc& desc )
    : Provider( desc )
{
    if ( !isOK() ) return;

    inputdata_.allowNull(true);

    mGetFloatInterval( gate_, gateStr() );
    gate_.scale( 1.f/zFactor() );

    mGetBool( dosteer_, steeringStr() );
    mGetEnum( extension_, extensionStr() );
    if ( extension_>=mExtensionCube )
	mGetBinID( stepout_, stepoutStr() )
    else
    {
	mGetBinID( pos0_, pos0Str() )
	mGetBinID( pos1_, pos1Str() )

	if ( extension_==mExtensionRot90 )
	{
	    int maxstepout = mMAX( mMAX( abs(pos0_.inl()), abs(pos1_.inl()) ),
				   mMAX( abs(pos0_.crl()), abs(pos1_.crl()) ) );
	    stepout_ = BinID( maxstepout, maxstepout );
	}
	else
	    stepout_ = BinID(mMAX(abs(pos0_.inl()),abs(pos1_.inl())),
			     mMAX(abs(pos0_.crl()),abs(pos1_.crl())) );


    }
    getTrcPos();
    desgate_ = gate_;
}


Semblance::~Semblance()
{}


bool Semblance::getTrcPos()
{
    trcpos_.erase();
    if ( extension_==mExtensionCube )
    {
	BinID bid;
	for ( bid.inl()=-stepout_.inl(); bid.inl()<=stepout_.inl();
					 bid.inl()++ )
	for ( bid.crl()=-stepout_.crl(); bid.crl()<=stepout_.crl();
					 bid.crl()++ )
	trcpos_ += bid;
    }
    else if ( extension_==mExtensionCross || extension_==mExtensionAllDir
	      || extension_==mExtensionDiagonal )
    {
	trcpos_ += BinID::noStepout();

	const bool is2d = getDesc().is2D();
	if ( extension_==mExtensionCross )
	{
	    trcpos_ += BinID(0,stepout_.crl());
	    if ( !is2d )
		trcpos_ += BinID(stepout_.inl(),0);

	    trcpos_ += BinID(0,-stepout_.crl());
	    if ( !is2d )
		trcpos_ += BinID(-stepout_.inl(),0);
	}
	else if ( extension_==mExtensionAllDir )
	{
	    trcpos_ += BinID(-stepout_.inl(),stepout_.crl());
	    trcpos_ += BinID(0,stepout_.crl());
	    trcpos_ += BinID(stepout_.inl(),stepout_.crl());
	    trcpos_ += BinID(stepout_.inl(),0);
	    trcpos_ += BinID(stepout_.inl(),-stepout_.crl());
	    trcpos_ += BinID(0,-stepout_.crl());
	    trcpos_ += BinID(-stepout_.inl(),-stepout_.crl());
	    trcpos_ += BinID(-stepout_.inl(),0);
	}
	else
	{
	    trcpos_ += BinID(-stepout_.inl(),stepout_.crl());
	    trcpos_ += BinID(stepout_.inl(),stepout_.crl());
	    trcpos_ += BinID(stepout_.inl(),-stepout_.crl());
	    trcpos_ += BinID(-stepout_.inl(),-stepout_.crl());
	}
    }
    else
    {
	trcpos_ += pos0_;
	trcpos_ += pos1_;

	if ( extension_==mExtensionRot90 )
	{
	    trcpos_ += BinID(pos0_.crl(),-pos0_.inl());
	    trcpos_ += BinID(pos1_.crl(),-pos1_.inl());
	}
	else if ( extension_==mExtensionRot180 )
	{
	    trcpos_ += BinID(-pos0_.inl(),-pos0_.crl());
	    trcpos_ += BinID(-pos1_.inl(),-pos1_.crl());
	}
    }

    if ( dosteer_ )
    {
	steerindexes_.erase();
	for ( int idx=0; idx<trcpos_.size(); idx++ )
	    steerindexes_ += getSteeringIndex( trcpos_[idx] );
    }

    return true;
}


bool Semblance::getInputOutput( int input, TypeSet<int>& res ) const
{
    if ( !dosteer_ || !input ) return Provider::getInputOutput( input, res );

    for ( int idx=0; idx<trcpos_.size(); idx++ )
	res += steerindexes_[idx];

    return true;
}


bool Semblance::getInputData( const BinID& relpos, int zintv )
{
    inputdata_.erase();
    while ( inputdata_.size() < trcpos_.size() )
	inputdata_ += 0;

    int nrvalidtrcs = 0;
    const BinID bidstep = inputs_[0]->getStepoutStep();
    for ( int idx=0; idx<trcpos_.size(); idx++ )
    {
	const bool atcenterpos = trcpos_[idx] == BinID::noStepout();
	const BinID truepos = relpos + trcpos_[idx]*bidstep;
	const DataHolder* data = inputs_[0]->getData( truepos, zintv );
	if ( atcenterpos && !data )
	    return false;

	if ( !data )
	    continue;

	inputdata_.replace( idx, data );
	nrvalidtrcs++;
    }

    if ( nrvalidtrcs==0 )
	return false;

    dataidx_ = getDataIndex( 0 );

    steeringdata_ = dosteer_ ? inputs_[1]->getData( relpos, zintv ) : 0;
    if ( dosteer_ && !steeringdata_ )
	return false;

    return true;
}


bool Semblance::computeData( const DataHolder& output, const BinID& relpos,
			      int z0, int nrsamples, int threadid ) const
{
    if ( inputdata_.isEmpty() ) return false;

    const Interval<int> samplegate( mNINT32(gate_.start_/refstep_),
				    mNINT32(gate_.stop_/refstep_) );

    const int gatesz = samplegate.width() + 1;
    const int nrtraces = inputdata_.size();

    mAllocVarLenArr( float, cache, nrtraces*gatesz );
    ObjectSet<float> semblanceinput;

    for ( int idx=0; idx<nrsamples; idx++ )
    {
	int offset = 0;
	semblanceinput.erase();

	for ( int trcidx=0; trcidx<nrtraces; trcidx++ )
	{
	    semblanceinput += mVarLenArr(cache)+offset;

	    ValueSeries<float>* serie = dosteer_
		? steeringdata_->series( steerindexes_[trcidx] )
		: 0;

	    const DataHolder* data = inputdata_[trcidx];
	    for ( int zidx=samplegate.start_; zidx<=samplegate.stop_ ; zidx++ )
	    {
		float sampleidx = mCast( float, idx + zidx );
		if ( serie )
		    sampleidx += serie->value(z0+idx-steeringdata_->z0_);

		float traceval = mUdf(float);
		if ( data )
		{
		    traceval = dosteer_
			? getInterpolInputValue( *data, dataidx_, sampleidx, z0)
			: getInputValue( *data, dataidx_, (int)sampleidx, z0 );
		}

		cache[offset] = traceval;
		offset++;
	    }
	}

	const float semb =
	    semblance( semblanceinput, Interval<int>(0,gatesz-1) );

	setOutputValue( output, 0, idx, z0, semb );
    }

    return true;
}


const BinID* Semblance::reqStepout( int inp, int out ) const
{ return 0; }


const BinID* Semblance::desStepout( int inp, int out ) const
{ return inp ? 0 : &stepout_; }


#define mAdjustGate( cond, gatebound, plus )\
{\
    if ( cond )\
    {\
	int minbound = (int)(gatebound / refstep_);\
	int incvar = plus ? 1 : -1;\
	gatebound = (minbound+incvar) * refstep_;\
    }\
}

void Semblance::prepPriorToBoundsCalc()
{
    float maxdist = 0.f;
    if ( dosteer_ )
    {
	maxdist = stepout_.crl() * getApplicableCrlDist( false );
	if ( !is2D() )
	    maxdist = mMAX( stepout_.inl()*inlDist(), maxdist );
    }

    const float maxsecdip = maxSecureDip();
    desgate_ = Interval<float>( gate_.start_-maxdist*maxsecdip,
				gate_.stop_+maxdist*maxsecdip );

     const int truestep = mNINT32( refstep_*zFactor() );
     if ( truestep == 0 )
	 return Provider::prepPriorToBoundsCalc();

     bool chgstartr = mNINT32(gate_.start_*zFactor()) % truestep ;
     bool chgstopr = mNINT32(gate_.stop_*zFactor()) % truestep;
    bool chgstartd = mNINT32(desgate_.start_*zFactor()) % truestep;
    bool chgstopd = mNINT32(desgate_.stop_*zFactor()) % truestep;

    mAdjustGate( chgstartr, gate_.start_, false )
	    mAdjustGate( chgstopr, gate_.stop_, true )
	    mAdjustGate( chgstartd, desgate_.start_, false )
	    mAdjustGate( chgstopd, desgate_.stop_, true )

    Provider::prepPriorToBoundsCalc();
}


const Interval<float>* Semblance::reqZMargin( int inp, int ) const
{
    return inp ? 0 : &gate_;
}


const Interval<float>* Semblance::desZMargin( int inp, int ) const
{
    return inp ? 0 : &desgate_;
}

} // namespace Attrib
