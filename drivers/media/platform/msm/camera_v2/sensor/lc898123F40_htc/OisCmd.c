/**
 * @brief		OIS system command for LC898123 F40
 *
 * @author		Copyright (C) 2016, ON Semiconductor, all right reserved.
 *
 * @file		OisCmd.c
 * @date		svn:$Date:: 2016-06-22 10:57:58 +0900#$
 * @version	svn:$Revision: 59 $
 * @attention
 **/

#define		__OISCMD__

#if 0
#include	<stdlib.h>	
#include	<math.h>	
#else
#include <linux/kernel.h>
#endif
#include	"Ois.h"

#if 0
extern	void RamWrite32A(INT_32 addr, INT_32 data);
#else
extern	void RamWrite32A(UINT_16 addr, UINT_32 data);
#endif
extern 	void RamRead32A( UINT_16 addr, void * data );
extern void	WitTim( UINT_16 );

UINT_32	UlBufDat[ 64 ] ;							

void	IniCmd( void ) ;							
void	IniPtAve( void ) ;							
void	MesFil( UINT_8 ) ;							
void	MeasureStart( INT_32 , INT_32 , INT_32 ) ;	
void	MeasureStart2( INT_32 , INT_32 , INT_32 , UINT_16 );	
void	MeasureWait( void ) ;						
void	MemoryClear( UINT_16 , UINT_16 ) ;			
void	SetWaitTime( UINT_16 ) ; 					

UINT_32	TneOff( UnDwdVal, UINT_8 ) ;				
UINT_32	TneOff_3Bit( UnDwdVal, UINT_8 , UINT_8 ) ;		
UINT_32	TneBia( UnDwdVal, UINT_8 ) ;				
UINT_32	TnePtp ( UINT_8	UcDirSel, UINT_8	UcBfrAft );
UINT_32	TneCen( UINT_8	UcTneAxs, UnDwdVal	StTneVal, UINT_8 UcDacSel);
UINT_32	LopGan( UINT_8	UcDirSel );
UINT_32	TneGvc( UINT_8	uc_mode );
UINT_8	TneHvc( void );
void	DacControl( UINT_8 UcMode, UINT_32 UiChannel, UINT_32 PuiData );

#ifdef	NEUTRAL_CENTER_FINE
void	TneFin( void ) ;							
#endif	

void	RdHallCalData( void ) ;
void	SetSinWavePara( UINT_8 , UINT_8 ) ;			
void	SetSineWave( UINT_8 , UINT_8 );
void	SetSinWavGenInt( void );
void	SetTransDataAdr( UINT_16  , UINT_32  ) ;	


#define 	MES_XG1			0						
#define 	MES_XG2			1						

#define 	HALL_ADJ		0
#define 	LOOPGAIN		1
#define 	THROUGH			2
#define 	NOISE			3
#define		OSCCHK			4
#define		GAINCURV		5
#define		SELFTEST		6


 #define 	TNE 			80						

 

 #define 	OFFSET_DIV		2						
 #define 	OFFSET_DIV_3BIT	0x2000					
 #define 	TIME_OUT		40						

 #define	BIAS_HLMT		(UINT_32)0xBF000000
 #define	BIAS_LLMT		(UINT_32)0x20000000

 
 #define 	MARGIN			0x0300					

 #define 	BIAS_ADJ_RANGE_XY	0xA3D6				

 #define 	HALL_MAX_RANGE_XY	BIAS_ADJ_RANGE_XY + MARGIN
 #define 	HALL_MIN_RANGE_XY	BIAS_ADJ_RANGE_XY - MARGIN


#ifdef	SEL_CLOSED_AF
 #define	BIAS_ADJ_RANGE_Z	0xAFDE				
 #define 	HALL_MAX_RANGE_Z	BIAS_ADJ_RANGE_Z + MARGIN
 #define 	HALL_MIN_RANGE_Z	BIAS_ADJ_RANGE_Z - MARGIN
#endif

 #define 	DECRE_CAL		0x0100					

#define		MESHGH	0x0630
#define		MESLOW	0x0634

#define		SENSITIVITY		2048	
#define		PSENS_MARG		(2048 / 4)	
#define		POSTURETH_P		(SENSITIVITY - PSENS_MARG)	
#define		POSTURETH_M		(-POSTURETH_P)				


#define		SLT_OFFSET		(0x0C30)
#define		LENS_MARGIN		(0x0800)
#define		PIXEL_SIZE		(1.40f)							
#define		SPEC_RANGE		(158.0f)						
#define		SPEC_PIXEL		(PIXEL_SIZE / SPEC_RANGE)		
#define ULTHDVAL	0x01000000								

INT_16		SsNvcX = 1 ;									
INT_16		SsNvcY = 1 ;									

const UINT_8	UcDacArray[ 7 ]	= {
	0x06,
	0x05,
	0x04,
	0x03,
	0x02,
	0x01,
	0x00
} ;

void	MemClr( UINT_8	*NcTgtPtr, UINT_16	UsClrSiz )
{
	UINT_16	UsClrIdx ;

	for ( UsClrIdx = 0 ; UsClrIdx < UsClrSiz ; UsClrIdx++ )
	{
		*NcTgtPtr	= 0 ;
		NcTgtPtr++ ;
	}
}


UINT_32	TneRun( void )
{
	UINT_32	UlHlySts, UlHlxSts, UlAtxSts, UlAtySts, UlGvcSts ;
	UnDwdVal		StTneVal ;
	UINT_32	UlFinSts, UlReadVal ;
	UINT_32	UlCurDac ;

	OisDis( ) ;					
	RtnCen( BOTH_OFF ) ;		
	WitTim( TNE ) ;


	RamWrite32A( HALL_RAM_HXOFF,  0x00000000 ) ;			
	RamWrite32A( HALL_RAM_HYOFF,  0x00000000 ) ;			
	RamWrite32A( HallFilterCoeffX_hxgain0 , SXGAIN_LOP ) ;
	RamWrite32A( HallFilterCoeffY_hygain0 , SYGAIN_LOP ) ;
	DacControl( 0 , HLXBO , XY_BIAS ) ;
	RamWrite32A( StCaliData_UiHallBias_X , XY_BIAS ) ;
	DacControl( 0 , HLYBO , XY_BIAS ) ;
	RamWrite32A( StCaliData_UiHallBias_Y , XY_BIAS ) ;

	RamWrite32A( CMD_IO_ADR_ACCESS , VGAVREF ) ;
	RamRead32A(  CMD_IO_DAT_ACCESS , &UlCurDac ) ;			
	UlCurDac = (UlCurDac & 0x00070000) | XY_OFST;
	RamWrite32A( CMD_IO_ADR_ACCESS , VGAVREF ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS , UlCurDac ) ;			

	
	StTneVal.UlDwdVal	= TnePtp( Y_DIR , PTP_BEFORE ) ;
	UlHlySts	= TneCen( Y_DIR, StTneVal, OFFDAC_3BIT ) ;
	RtnCen( YONLY_ON ) ;		
	WitTim( TNE ) ;

	
	StTneVal.UlDwdVal	= TnePtp( X_DIR , PTP_BEFORE ) ;
	UlHlxSts	= TneCen( X_DIR, StTneVal, OFFDAC_3BIT ) ;
	RtnCen( XONLY_ON ) ;		
	WitTim( TNE ) ;

	
	StTneVal.UlDwdVal	= TnePtp( Y_DIR , PTP_AFTER ) ;
	UlHlySts	= TneCen( Y_DIR, StTneVal, OFFDAC_3BIT ) ;
	RtnCen( YONLY_ON ) ;		
	WitTim( TNE ) ;

	
	StTneVal.UlDwdVal	= TnePtp( X_DIR , PTP_AFTER ) ;
	UlHlxSts	= TneCen( X_DIR, StTneVal, OFFDAC_3BIT ) ;
	RtnCen( BOTH_OFF ) ;		

#ifdef	NEUTRAL_CENTER
	TneHvc();
#endif	

	WitTim( TNE ) ;

	StAdjPar.StHalAdj.UsAdxOff = StAdjPar.StHalAdj.UsHlxCna  ;
	StAdjPar.StHalAdj.UsAdyOff = StAdjPar.StHalAdj.UsHlyCna  ;

	RamWrite32A( HALL_RAM_HXOFF,  (UINT_32)((StAdjPar.StHalAdj.UsAdxOff << 16 ) & 0xFFFF0000 )) ;
	RamWrite32A( HALL_RAM_HYOFF,  (UINT_32)((StAdjPar.StHalAdj.UsAdyOff << 16 ) & 0xFFFF0000 )) ;

	RamRead32A( StCaliData_UiHallOffset_X , &UlReadVal ) ;
	StAdjPar.StHalAdj.UsHlxOff = (UINT_16)( UlReadVal ) ;


	RamRead32A( StCaliData_UiHallBias_X , &UlReadVal ) ;
	StAdjPar.StHalAdj.UsHlxGan = (UINT_16)( UlReadVal >> 16 ) ;

	RamRead32A( StCaliData_UiHallOffset_Y , &UlReadVal ) ;
	StAdjPar.StHalAdj.UsHlyOff = (UINT_16)( UlReadVal ) ;


	RamRead32A( StCaliData_UiHallBias_Y , &UlReadVal ) ;
	StAdjPar.StHalAdj.UsHlyGan = (UINT_16)( UlReadVal >> 16 ) ;

#ifdef	NEUTRAL_CENTER_FINE
		TneFin();


		RamWrite32A( HALL_RAM_HXOFF,  (UINT_32)((StAdjPar.StHalAdj.UsAdxOff << 16 ) & 0xFFFF0000 )) ;
		RamWrite32A( HALL_RAM_HYOFF,  (UINT_32)((StAdjPar.StHalAdj.UsAdyOff << 16 ) & 0xFFFF0000 )) ;
#endif	

	RtnCen( BOTH_ON ) ;					
	WitTim( TNE ) ;

	UlAtxSts	= LopGan( X_DIR ) ;		
	UlAtySts	= LopGan( Y_DIR ) ;		

#ifdef		SEL_SHIFT_COR			
	UlGvcSts = TneGvc((UINT_8)0) ;
	UlGvcSts |= TneGvc((UINT_8)1) ;
#else		
	UlGvcSts = TneGvc((UINT_8)0) ;
#endif		

	UlFinSts	= ( UlHlxSts - EXE_END ) + ( UlHlySts - EXE_END ) + ( UlAtxSts - EXE_END ) + ( UlAtySts - EXE_END )  + ( UlGvcSts - EXE_END ) + EXE_END ;
	StAdjPar.StHalAdj.UlAdjPhs = UlFinSts ;

	return( UlFinSts ) ;
}


#ifdef	SEL_CLOSED_AF
UINT_32	TneRunZ( void )
{
	UINT_32	UlHlzSts, UlAtzSts ;
	UnDwdVal		StTneVal ;
	UINT_32	UlFinSts , UlReadVal ;
	UINT_32	UlCurDac ;

	RtnCen( ZONLY_OFF ) ;
	WitTim( TNE ) ;



	RamWrite32A( CLAF_RAMA_AFOFFSET,  0x00000000 ) ;		
	RamWrite32A( CLAF_Gain_afloop2 , SZGAIN_LOP ) ;
	DacControl( 0 , HLAFBO , Z_BIAS ) ;
	RamWrite32A( StCaliData_UiHallBias_AF , Z_BIAS) ;
	DacControl( 0 , HLAFO, Z_OFST ) ;
	RamWrite32A( StCaliData_UiHallOffset_AF , Z_OFST ) ;

	RamWrite32A( CMD_IO_ADR_ACCESS , VGAVREF ) ;
	RamRead32A(  CMD_IO_DAT_ACCESS , &UlCurDac ) ;			
	UlCurDac = (UlCurDac & 0x00000707) | Z_OFST;
	RamWrite32A( CMD_IO_ADR_ACCESS , VGAVREF ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS , UlCurDac ) ;			

	
	StTneVal.UlDwdVal	= TnePtp( Z_DIR , PTP_BEFORE ) ;
	UlHlzSts	= TneCen( Z_DIR, StTneVal, OFFDAC_8BIT ) ;

	WitTim( TNE ) ;

	UlReadVal = 0x00010000 - (UINT_32)StAdjPar.StHalAdj.UsHlzCna ;
	StAdjPar.StHalAdj.UsAdzOff = (UINT_16)UlReadVal ;

	RamWrite32A( CLAF_RAMA_AFOFFSET,  (UINT_32)((StAdjPar.StHalAdj.UsAdzOff << 16 ) & 0xFFFF0000 )) ;

	RamRead32A( StCaliData_UiHallOffset_AF , &UlReadVal ) ;
	StAdjPar.StHalAdj.UsHlzOff = (UINT_16)( UlReadVal >> 16 ) ;

	RamRead32A( StCaliData_UiHallBias_AF , &UlReadVal ) ;
	StAdjPar.StHalAdj.UsHlzGan = (UINT_16)( UlReadVal >> 16 ) ;

	RtnCen( ZONLY_ON ) ;				

	WitTim( TNE ) ;

	UlAtzSts	= LopGan( Z_DIR ) ;		

	UlFinSts	= ( UlHlzSts - EXE_END ) + ( UlAtzSts - EXE_END ) + EXE_END ;
	StAdjPar.StHalAdj.UlAdjPhs = UlFinSts ;

	return( UlFinSts ) ;
}

UINT_32	TneRunA( void )
{
	UINT_32	UlFinSts ;

	UlFinSts = TneRunZ();
	UlFinSts |= TneRun();

	StAdjPar.StHalAdj.UlAdjPhs = UlFinSts ;
	return( UlFinSts ) ;
}

#endif


UINT_32	TnePtp( UINT_8	UcDirSel, UINT_8	UcBfrAft )
{
	UnDwdVal		StTneVal ;
	INT_32			SlMeasureParameterA , SlMeasureParameterB ;
	INT_32			SlMeasureParameterNum ;
	INT_32			SlMeasureMaxValue, SlMeasureMinValue ;

	SlMeasureParameterNum	=	1800 ;		

	if( UcDirSel == X_DIR ) {								
		SlMeasureParameterA		=	HALL_RAM_HXIDAT ;		
		SlMeasureParameterB		=	HALL_RAM_HYIDAT ;		
	} else if( UcDirSel == Y_DIR ) {						
		SlMeasureParameterA		=	HALL_RAM_HYIDAT ;		
		SlMeasureParameterB		=	HALL_RAM_HXIDAT ;		
#ifdef	SEL_CLOSED_AF
	} else {												
		SlMeasureParameterA		=	CLAF_RAMA_AFADIN ;		
		SlMeasureParameterB		=	CLAF_RAMA_AFADIN ;		
#endif
	}
	SetSinWavGenInt();

	RamWrite32A( SinWave_Offset		,	0x105E36 ) ;									
	RamWrite32A( SinWave_Gain		,	0x7FFFFFFF ) ;									
	RamWrite32A( SinWaveC_Regsiter	,	0x00000001 ) ;									
	if( UcDirSel == X_DIR ) {
		SetTransDataAdr( SinWave_OutAddr	,	(UINT_32)HALL_RAM_SINDX1 ) ;		
	}else if( UcDirSel == Y_DIR ){
		SetTransDataAdr( SinWave_OutAddr	,	(UINT_32)HALL_RAM_SINDY1 ) ;		
#ifdef	SEL_CLOSED_AF
	}else{
		SetTransDataAdr( SinWave_OutAddr	,	(UINT_32)CLAF_RAMA_AFOUT ) ;		
#endif
	}

	MesFil( THROUGH ) ;					

	MeasureStart2( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB , 1 ) ;	

	MeasureWait() ;						

	RamWrite32A( SinWaveC_Regsiter	,	0x00000000 ) ;									

	if( UcDirSel == X_DIR ) {
		SetTransDataAdr( SinWave_OutAddr	,	(UINT_32)0x00000000 ) ;			
		RamWrite32A( HALL_RAM_SINDX1		,	0x00000000 ) ;							
	}else if( UcDirSel == Y_DIR ){
		SetTransDataAdr( SinWave_OutAddr	,	(UINT_32)0x00000000 ) ;			
		RamWrite32A( HALL_RAM_SINDY1		,	0x00000000 ) ;							
#ifdef	SEL_CLOSED_AF
	}else{
		SetTransDataAdr( SinWave_OutAddr	,	(UINT_32)0x00000000 ) ;			
		RamWrite32A( CLAF_RAMA_AFOUT		,	0x00000000 ) ;							
#endif
	}
	RamRead32A( StMeasFunc_MFA_SiMax1 , ( UINT_32 * )&SlMeasureMaxValue ) ;		
	RamRead32A( StMeasFunc_MFA_SiMin1 , ( UINT_32 * )&SlMeasureMinValue ) ;		

	StTneVal.StDwdVal.UsHigVal = (UINT_16)((SlMeasureMaxValue >> 16) & 0x0000FFFF );
	StTneVal.StDwdVal.UsLowVal = (UINT_16)((SlMeasureMinValue >> 16) & 0x0000FFFF );


	if( UcBfrAft == 0 ) {
		if( UcDirSel == X_DIR ) {
			StAdjPar.StHalAdj.UsHlxCen	= ( ( INT_16 )StTneVal.StDwdVal.UsHigVal + ( INT_16 )StTneVal.StDwdVal.UsLowVal ) / 2 ;
			StAdjPar.StHalAdj.UsHlxMax	= StTneVal.StDwdVal.UsHigVal ;
			StAdjPar.StHalAdj.UsHlxMin	= StTneVal.StDwdVal.UsLowVal ;
		} else if( UcDirSel == Y_DIR ){
			StAdjPar.StHalAdj.UsHlyCen	= ( ( INT_16 )StTneVal.StDwdVal.UsHigVal + ( INT_16 )StTneVal.StDwdVal.UsLowVal ) / 2 ;
			StAdjPar.StHalAdj.UsHlyMax	= StTneVal.StDwdVal.UsHigVal ;
			StAdjPar.StHalAdj.UsHlyMin	= StTneVal.StDwdVal.UsLowVal ;
#ifdef	SEL_CLOSED_AF
		} else {
			StAdjPar.StHalAdj.UsHlzCen	= ( ( INT_16 )StTneVal.StDwdVal.UsHigVal + ( INT_16 )StTneVal.StDwdVal.UsLowVal ) / 2 ;
			StAdjPar.StHalAdj.UsHlzMax	= StTneVal.StDwdVal.UsHigVal ;
			StAdjPar.StHalAdj.UsHlzMin	= StTneVal.StDwdVal.UsLowVal ;

#endif
		}
	} else {
		if( UcDirSel == X_DIR ){
			StAdjPar.StHalAdj.UsHlxCna	= ( ( INT_16 )StTneVal.StDwdVal.UsHigVal + ( INT_16 )StTneVal.StDwdVal.UsLowVal ) / 2 ;
			StAdjPar.StHalAdj.UsHlxMxa	= StTneVal.StDwdVal.UsHigVal ;
			StAdjPar.StHalAdj.UsHlxMna	= StTneVal.StDwdVal.UsLowVal ;
		} else if( UcDirSel == Y_DIR ){
			StAdjPar.StHalAdj.UsHlyCna	= ( ( INT_16 )StTneVal.StDwdVal.UsHigVal + ( INT_16 )StTneVal.StDwdVal.UsLowVal ) / 2 ;
			StAdjPar.StHalAdj.UsHlyMxa	= StTneVal.StDwdVal.UsHigVal ;
			StAdjPar.StHalAdj.UsHlyMna	= StTneVal.StDwdVal.UsLowVal ;
#ifdef	SEL_CLOSED_AF
		} else {
			StAdjPar.StHalAdj.UsHlzCna	= ( ( INT_16 )StTneVal.StDwdVal.UsHigVal + ( INT_16 )StTneVal.StDwdVal.UsLowVal ) / 2 ;
			StAdjPar.StHalAdj.UsHlzMxa	= StTneVal.StDwdVal.UsHigVal ;
			StAdjPar.StHalAdj.UsHlzMna	= StTneVal.StDwdVal.UsLowVal ;

#endif
		}
	}

	StTneVal.StDwdVal.UsHigVal	= 0x7fff - StTneVal.StDwdVal.UsHigVal ;		
	StTneVal.StDwdVal.UsLowVal	= StTneVal.StDwdVal.UsLowVal - 0x8000 ; 	


	return( StTneVal.UlDwdVal ) ;
}

UINT_16	UsValBef,UsValNow ;
UINT_32	UlValBefB,UlValNowB ;
UINT_32	TneCen( UINT_8	UcTneAxs, UnDwdVal	StTneVal, UINT_8 UcDacSel)
{
	UINT_8 	UcTmeOut, UcTofRst ;
	UINT_16	UsBiasVal ;
	UINT_32	UlTneRst, UlBiasVal , UlValNow ;
	UINT_16	UsHalMaxRange , UsHalMinRange ;

	UcTmeOut	= 1 ;
	UlTneRst	= FAILURE ;
	UcTofRst	= FAILURE ;

#ifdef	SEL_CLOSED_AF
	if(UcTneAxs == Z_DIR){
		UsHalMaxRange = HALL_MAX_RANGE_Z ;
		UsHalMinRange = HALL_MIN_RANGE_Z ;
	}else{
		UsHalMaxRange = HALL_MAX_RANGE_XY;
		UsHalMinRange = HALL_MIN_RANGE_XY;
	}
#else
	UsHalMaxRange = HALL_MAX_RANGE_XY ;
	UsHalMinRange = HALL_MIN_RANGE_XY ;
#endif

	if(UcTneAxs == X_DIR){
		RamRead32A( StCaliData_UiHallBias_X , &UlValNowB ) ;
		UlValBefB = UlValNowB ;
	}else if(UcTneAxs == Y_DIR){
		RamRead32A( StCaliData_UiHallBias_Y , &UlValNowB ) ;
		UlValBefB = UlValNowB ;
	}

	if( UcDacSel == 1){				

		StTneVal.UlDwdVal	= TneOff_3Bit( StTneVal, UcTneAxs , 0 ) ;		
		UcTofRst	= SUCCESS ;		
	}

	while ( UlTneRst && (UINT_32)UcTmeOut )
	{
		UlValBefB = UlValNowB ;
		
		if( UcTofRst == FAILURE ) {
			StTneVal.UlDwdVal	= TneOff_3Bit( StTneVal, UcTneAxs , 1 ) ;		
		} else {
			StTneVal.UlDwdVal	= TneBia( StTneVal, UcTneAxs ) ;		
			UcTofRst	= FAILURE ;
		}
		if(UcTneAxs == X_DIR){
			RamRead32A( StCaliData_UiHallBias_X , &UlValNowB ) ;
		}else if(UcTneAxs == Y_DIR){
			RamRead32A( StCaliData_UiHallBias_Y , &UlValNowB ) ;
		}
		if((( UlValBefB == BIAS_HLMT ) && ( UlValNowB == BIAS_HLMT ))
		|| (( UlValBefB == BIAS_LLMT ) && ( UlValNowB == BIAS_LLMT ))){
			UcTmeOut += 20;
		}

		if( (StTneVal.StDwdVal.UsHigVal > MARGIN ) && (StTneVal.StDwdVal.UsLowVal > MARGIN ) )	
		{
			UcTofRst	= SUCCESS ;
			UsValBef = UsValNow = 0x0000 ;
		}else if( (StTneVal.StDwdVal.UsHigVal <= MARGIN ) && (StTneVal.StDwdVal.UsLowVal <= MARGIN ) ){
			UcTofRst	= SUCCESS ;
			UlTneRst	= (UINT_32)FAILURE ;
		}else{
			UcTofRst	= FAILURE ;

			UsValBef = UsValNow ;

			if( UcTneAxs == X_DIR  ) {
				RamRead32A( StCaliData_UiHallOffset_X , &UlValNow ) ;
				UsValNow = (UINT_16)( UlValNow ) ;

			}else if( UcTneAxs == Y_DIR ){
				RamRead32A( StCaliData_UiHallOffset_Y , &UlValNow ) ;
				UsValNow = (UINT_16)( UlValNow ) ;

#ifdef	SEL_CLOSED_AF
			}else{
				RamRead32A( StCaliData_UiHallOffset_AF , &UlValNow ) ;
				UsValNow = (UINT_16)( UlValNow ) ;

#endif
			}
			if( (( UsValBef == 0x0006 ) && ( UsValNow == 0x0006 ))
			 || (( UsValBef == 0x0000 ) && ( UsValNow == 0x0000 )) )
			{
				UcTmeOut += 20;
				if( UcTneAxs == X_DIR ) {
					RamRead32A( StCaliData_UiHallBias_X , &UlBiasVal ) ;
					UsBiasVal = (UINT_16)( UlBiasVal >> 16 ) ;

				}else if( UcTneAxs == Y_DIR ){
					RamRead32A( StCaliData_UiHallBias_Y , &UlBiasVal ) ;
					UsBiasVal = (UINT_16)( UlBiasVal >> 16 ) ;
#ifdef	SEL_CLOSED_AF
				}else{
					RamRead32A( StCaliData_UiHallBias_AF , &UlBiasVal ) ;
					UsBiasVal = (UINT_16)( UlBiasVal >> 16 ) ;
#endif
				}

				if( UsBiasVal > DECRE_CAL )
				{
					UsBiasVal -= DECRE_CAL ;
				}

				if( UcTneAxs == X_DIR ) {
					UlBiasVal = ( UINT_32 )( UsBiasVal << 16 ) ;
					DacControl( 0 , HLXBO , UlBiasVal ) ;
					RamWrite32A( StCaliData_UiHallBias_X , UlBiasVal ) ;
				}else if( UcTneAxs == Y_DIR ){
					UlBiasVal = ( UINT_32 )( UsBiasVal << 16 ) ;
					DacControl( 0 , HLYBO , UlBiasVal ) ;
					RamWrite32A( StCaliData_UiHallBias_Y , UlBiasVal ) ;
#ifdef	SEL_CLOSED_AF
				}else{
					UlBiasVal = ( UINT_32 )( UsBiasVal << 16 ) ;
					DacControl( 0 , HLAFBO , UlBiasVal ) ;
					RamWrite32A( StCaliData_UiHallBias_AF , UlBiasVal ) ;
#endif
				}
			}
		}

		if((( (UINT_16)0xFFFF - ( StTneVal.StDwdVal.UsHigVal + StTneVal.StDwdVal.UsLowVal )) < UsHalMaxRange )
		&& (( (UINT_16)0xFFFF - ( StTneVal.StDwdVal.UsHigVal + StTneVal.StDwdVal.UsLowVal )) > UsHalMinRange ) ) {
			if(UcTofRst	== SUCCESS)
			{
				UlTneRst	= (UINT_32)SUCCESS ;
				break ;
			}
		}
		UlTneRst	= (UINT_32)FAILURE ;
		UcTmeOut++ ;

		if ( UcTmeOut >= TIME_OUT ) {		
			UcTmeOut	= 0 ;
		}
	}

	SetSinWavGenInt() ;		

	if( UlTneRst == (UINT_32)FAILURE ) {
		if( UcTneAxs == X_DIR ) {
			UlTneRst					= EXE_HXADJ ;
			StAdjPar.StHalAdj.UsHlxGan	= 0xFFFF ;
			StAdjPar.StHalAdj.UsHlxOff	= 0xFFFF ;
		}else if( UcTneAxs == Y_DIR ) {
			UlTneRst					= EXE_HYADJ ;
			StAdjPar.StHalAdj.UsHlyGan	= 0xFFFF ;
			StAdjPar.StHalAdj.UsHlyOff	= 0xFFFF ;
#ifdef	SEL_CLOSED_AF
		} else {
			UlTneRst					= EXE_HZADJ ;
			StAdjPar.StHalAdj.UsHlzGan	= 0xFFFF ;
			StAdjPar.StHalAdj.UsHlzOff	= 0xFFFF ;
#endif
		}
	} else {
		UlTneRst	= EXE_END ;
	}

	return( UlTneRst ) ;
}

UINT_32	TneBia( UnDwdVal	StTneVal, UINT_8	UcTneAxs )
{
	UINT_32			UlSetBia ;
	UINT_16			UsHalAdjRange;
#ifdef	SEL_CLOSED_AF
	if(UcTneAxs == Z_DIR){
		UsHalAdjRange = BIAS_ADJ_RANGE_Z ;
	}else{
		UsHalAdjRange = BIAS_ADJ_RANGE_XY ;
	}
#else
		UsHalAdjRange = BIAS_ADJ_RANGE_XY ;
#endif

	if( UcTneAxs == X_DIR ) {
		RamRead32A( StCaliData_UiHallBias_X , &UlSetBia ) ;
	} else if( UcTneAxs == Y_DIR ) {
		RamRead32A( StCaliData_UiHallBias_Y , &UlSetBia ) ;
#ifdef	SEL_CLOSED_AF
	} else {
		RamRead32A( StCaliData_UiHallBias_AF , &UlSetBia ) ;
#endif
	}

	if( UlSetBia == 0x00000000 )	UlSetBia = 0x01000000 ;
	UlSetBia = (( UlSetBia >> 16 ) & (UINT_32)0x0000FF00 ) ;
	UlSetBia *= (UINT_32)UsHalAdjRange ;
	if((UINT_32)( StTneVal.StDwdVal.UsHigVal + StTneVal.StDwdVal.UsLowVal ) >= (UINT_32)0xFFFF )
	{
		UlSetBia = BIAS_HLMT ;
	}else{
		UlSetBia /= (UINT_32)( 0xFFFF - ( StTneVal.StDwdVal.UsHigVal + StTneVal.StDwdVal.UsLowVal )) ;
		if( UlSetBia > (UINT_32)0x0000FFFF )		UlSetBia = 0x0000FFFF ;
		UlSetBia = ( UlSetBia << 16 ) ;
		if( UlSetBia > BIAS_HLMT )		UlSetBia = BIAS_HLMT ;
		if( UlSetBia < BIAS_LLMT )		UlSetBia = BIAS_LLMT ;
	}

	if( UcTneAxs == X_DIR ) {
		DacControl( 0 , HLXBO , UlSetBia ) ;
		RamWrite32A( StCaliData_UiHallBias_X , UlSetBia) ;
	} else if( UcTneAxs == Y_DIR ){
		DacControl( 0 , HLYBO , UlSetBia ) ;
		RamWrite32A( StCaliData_UiHallBias_Y , UlSetBia) ;
#ifdef	SEL_CLOSED_AF
	} else {
		DacControl( 0 , HLAFBO , UlSetBia ) ;
		RamWrite32A( StCaliData_UiHallBias_AF , UlSetBia) ;
#endif
	}

	StTneVal.UlDwdVal	= TnePtp( UcTneAxs , PTP_AFTER ) ;

	return( StTneVal.UlDwdVal ) ;
}


UINT_32	TneOff_3Bit( UnDwdVal	StTneVal, UINT_8	UcTneAxs , UINT_8 UcPtpMod )
{
	INT_16	SsCenVal ;											
	UINT_32	UlDacDat, UlCurDac ;						
	UINT_8	i, index ;

	if( UcTneAxs == X_DIR ) {
		RamWrite32A( CMD_IO_ADR_ACCESS , VGAVREF ) ;
		RamRead32A(  CMD_IO_DAT_ACCESS , &UlCurDac ) ;			
		UlCurDac	&= 0x0000000F ;
	} else {
		RamWrite32A( CMD_IO_ADR_ACCESS , VGAVREF ) ;
		RamRead32A(  CMD_IO_DAT_ACCESS , &UlCurDac ) ;			
		UlCurDac	= ( UlCurDac & 0x00000F00 ) >> 8 ;
	}


	for( i = 0 ; i < 7 ; i++ ) {
		if( ( UINT_8 )UlCurDac == UcDacArray[ i ] ) {
			break ;
		}
	}

	SsCenVal	= ( INT_16 )(( StTneVal.StDwdVal.UsHigVal - StTneVal.StDwdVal.UsLowVal ) / OFFSET_DIV_3BIT );	
	if( SsCenVal < 0){
		SsCenVal = (INT_16)(( SsCenVal - 1 ) / OFFSET_DIV );
	}else{
		SsCenVal = (INT_16)(( SsCenVal + 1 ) / OFFSET_DIV );
	}

	index	= (i - ( INT_8 )SsCenVal) ;

	if( index > 6 ) {
		index	= 6 ;
	} else if( index < 0 ) {
		index	= 0 ;
	}

	UlDacDat	= ( UINT_32 )UcDacArray[ index ] ;

	if( UcTneAxs == X_DIR ) {									
		RamWrite32A( StCaliData_UiHallOffset_X , UlDacDat ) ;	

		RamWrite32A( CMD_IO_ADR_ACCESS , VGAVREF ) ;
		RamRead32A(  CMD_IO_DAT_ACCESS , &UlCurDac ) ;			
		UlDacDat	= ( UlCurDac & 0x000F0F00) | UlDacDat ;		

		RamWrite32A( CMD_IO_ADR_ACCESS , VGAVREF ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS , UlDacDat ) ;			


	} else if( UcTneAxs == Y_DIR ){								
		RamWrite32A( StCaliData_UiHallOffset_Y , UlDacDat ) ;	

		RamWrite32A( CMD_IO_ADR_ACCESS , VGAVREF ) ;
		RamRead32A(  CMD_IO_DAT_ACCESS , &UlCurDac ) ;			
		UlDacDat = ( UlCurDac & 0x000F000F ) | ( UlDacDat << 8 ) ;	

		RamWrite32A( CMD_IO_ADR_ACCESS , VGAVREF ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS , UlDacDat ) ;			

	}


	if( UcPtpMod ){
		StTneVal.UlDwdVal	= TnePtp( UcTneAxs, PTP_AFTER ) ;
	}

	return( StTneVal.UlDwdVal ) ;
}

void	MesFil( UINT_8	UcMesMod )		
{
	UINT_32	UlMeasFilaA , UlMeasFilaB , UlMeasFilaC ;
	UINT_32	UlMeasFilbA , UlMeasFilbB , UlMeasFilbC ;

	if( !UcMesMod ) {								

		UlMeasFilaA	=	0x02F19B01 ;	
		UlMeasFilaB	=	0x02F19B01 ;
		UlMeasFilaC	=	0x7A1CC9FF ;
		UlMeasFilbA	=	0x7FFFFFFF ;	
		UlMeasFilbB	=	0x00000000 ;
		UlMeasFilbC	=	0x00000000 ;

	} else if( UcMesMod == LOOPGAIN ) {				

		UlMeasFilaA	=	0x115CC757 ;	
		UlMeasFilaB	=	0x115CC757 ;
		UlMeasFilaC	=	0x5D467153 ;
		UlMeasFilbA	=	0x7F667431 ;	
		UlMeasFilbB	=	0x80998BCF ;
		UlMeasFilbC	=	0x7ECCE863 ;

	} else if( UcMesMod == THROUGH ) {				

		UlMeasFilaA	=	0x7FFFFFFF ;	
		UlMeasFilaB	=	0x00000000 ;
		UlMeasFilaC	=	0x00000000 ;
		UlMeasFilbA	=	0x7FFFFFFF ;	
		UlMeasFilbB	=	0x00000000 ;
		UlMeasFilbC	=	0x00000000 ;

	} else if( UcMesMod == NOISE ) {				

		UlMeasFilaA	=	0x02F19B01 ;	
		UlMeasFilaB	=	0x02F19B01 ;
		UlMeasFilaC	=	0x7A1CC9FF ;
		UlMeasFilbA	=	0x02F19B01 ;	
		UlMeasFilbB	=	0x02F19B01 ;
		UlMeasFilbC	=	0x7A1CC9FF ;

	} else if(UcMesMod == OSCCHK) {
		UlMeasFilaA	=	0x05C141BB ;	
		UlMeasFilaB	=	0x05C141BB ;
		UlMeasFilaC	=	0x747D7C88 ;
		UlMeasFilbA	=	0x05C141BB ;	
		UlMeasFilbB	=	0x05C141BB ;
		UlMeasFilbC	=	0x747D7C88 ;

	} else if( UcMesMod == SELFTEST ) {				

		UlMeasFilaA	=	0x115CC757 ;	
		UlMeasFilaB	=	0x115CC757 ;
		UlMeasFilaC	=	0x5D467153 ;
		UlMeasFilbA	=	0x7FFFFFFF ;	
		UlMeasFilbB	=	0x00000000 ;
		UlMeasFilbC	=	0x00000000 ;

	}

	RamWrite32A ( MeasureFilterA_Coeff_a1	, UlMeasFilaA ) ;
	RamWrite32A ( MeasureFilterA_Coeff_b1	, UlMeasFilaB ) ;
	RamWrite32A ( MeasureFilterA_Coeff_c1	, UlMeasFilaC ) ;

	RamWrite32A ( MeasureFilterA_Coeff_a2	, UlMeasFilbA ) ;
	RamWrite32A ( MeasureFilterA_Coeff_b2	, UlMeasFilbB ) ;
	RamWrite32A ( MeasureFilterA_Coeff_c2	, UlMeasFilbC ) ;

	RamWrite32A ( MeasureFilterB_Coeff_a1	, UlMeasFilaA ) ;
	RamWrite32A ( MeasureFilterB_Coeff_b1	, UlMeasFilaB ) ;
	RamWrite32A ( MeasureFilterB_Coeff_c1	, UlMeasFilaC ) ;

	RamWrite32A ( MeasureFilterB_Coeff_a2	, UlMeasFilbA ) ;
	RamWrite32A ( MeasureFilterB_Coeff_b2	, UlMeasFilbB ) ;
	RamWrite32A ( MeasureFilterB_Coeff_c2	, UlMeasFilbC ) ;
}

void	ClrMesFil( void )
{
	RamWrite32A ( MeasureFilterA_Delay_z11	, 0 ) ;
	RamWrite32A ( MeasureFilterA_Delay_z12	, 0 ) ;

	RamWrite32A ( MeasureFilterA_Delay_z21	, 0 ) ;
	RamWrite32A ( MeasureFilterA_Delay_z22	, 0 ) ;

	RamWrite32A ( MeasureFilterB_Delay_z11	, 0 ) ;
	RamWrite32A ( MeasureFilterB_Delay_z12	, 0 ) ;

	RamWrite32A ( MeasureFilterB_Delay_z21	, 0 ) ;
	RamWrite32A ( MeasureFilterB_Delay_z22	, 0 ) ;
}

void	MeasureStart( INT_32 SlMeasureParameterNum , INT_32 SlMeasureParameterA , INT_32 SlMeasureParameterB )
{
	MemoryClear( StMeasFunc_SiSampleNum , sizeof( MeasureFunction_Type ) ) ;
	RamWrite32A( StMeasFunc_MFA_SiMax1	 , 0x80000000 ) ;					
	RamWrite32A( StMeasFunc_MFB_SiMax2	 , 0x80000000 ) ;					
	RamWrite32A( StMeasFunc_MFA_SiMin1	 , 0x7FFFFFFF ) ;					
	RamWrite32A( StMeasFunc_MFB_SiMin2	 , 0x7FFFFFFF ) ;					

	SetTransDataAdr( StMeasFunc_MFA_PiMeasureRam1	, ( UINT_32 )SlMeasureParameterA ) ;		
	SetTransDataAdr( StMeasFunc_MFB_PiMeasureRam2	, ( UINT_32 )SlMeasureParameterB ) ;		
	RamWrite32A( StMeasFunc_MFA_SiSampleNumA	 	, 0 ) ;									
	RamWrite32A( StMeasFunc_MFB_SiSampleNumB	 	, 0 ) ;									
	RamWrite32A( StMeasFunc_PMC_UcPhaseMesMode		, 0 ) ;									
	ClrMesFil() ;																			
	SetWaitTime(50) ;
	RamWrite32A( StMeasFunc_MFB_SiSampleMaxB		, SlMeasureParameterNum ) ;				
	RamWrite32A( StMeasFunc_MFA_SiSampleMaxA		, SlMeasureParameterNum ) ;				
}


void	MeasureStart2( INT_32 SlMeasureParameterNum , INT_32 SlMeasureParameterA , INT_32 SlMeasureParameterB , UINT_16 UsTime )
{
	MemoryClear( StMeasFunc_SiSampleNum , sizeof( MeasureFunction_Type ) ) ;
	RamWrite32A( StMeasFunc_MFA_SiMax1	 , 0x80000001 ) ;					
	RamWrite32A( StMeasFunc_MFB_SiMax2	 , 0x80000001 ) ;					
	RamWrite32A( StMeasFunc_MFA_SiMin1	 , 0x7FFFFFFF ) ;					
	RamWrite32A( StMeasFunc_MFB_SiMin2	 , 0x7FFFFFFF ) ;					
	
	SetTransDataAdr( StMeasFunc_MFA_PiMeasureRam1	 , ( UINT_32 )SlMeasureParameterA ) ;		
	SetTransDataAdr( StMeasFunc_MFB_PiMeasureRam2	 , ( UINT_32 )SlMeasureParameterB ) ;		
	RamWrite32A( StMeasFunc_MFA_SiSampleNumA	 	, 0 ) ;									
	RamWrite32A( StMeasFunc_MFB_SiSampleNumB	 	, 0 ) ;									
	RamWrite32A( StMeasFunc_PMC_UcPhaseMesMode		, 0 ) ;									
	ClrMesFil() ;						
	SetWaitTime(UsTime) ;
	RamWrite32A( StMeasFunc_MFB_SiSampleMaxB		, SlMeasureParameterNum ) ;				
	RamWrite32A( StMeasFunc_MFA_SiSampleMaxA		, SlMeasureParameterNum ) ;				

}

void	MeasureWait( void )
{
	UINT_32	SlWaitTimerStA, SlWaitTimerStB ;
	UINT_16	UsTimeOut = 5000;

	do {
		RamRead32A( StMeasFunc_MFA_SiSampleMaxA, &SlWaitTimerStA ) ;
		RamRead32A( StMeasFunc_MFB_SiSampleMaxB, &SlWaitTimerStB ) ;
		UsTimeOut--;
	} while ( (SlWaitTimerStA || SlWaitTimerStB) && UsTimeOut );

}

void	MemoryClear( UINT_16 UsSourceAddress, UINT_16 UsClearSize )
{
	UINT_16	UsLoopIndex ;

	for ( UsLoopIndex = 0 ; UsLoopIndex < UsClearSize ;  ) {
		RamWrite32A( UsSourceAddress	, 	0x00000000 ) ;				
		UsSourceAddress += 4;
		UsLoopIndex += 4 ;
	}
}

#define 	ONE_MSEC_COUNT	20			
void	SetWaitTime( UINT_16 UsWaitTime )
{
	RamWrite32A( WaitTimerData_UiWaitCounter	, 0 ) ;
	RamWrite32A( WaitTimerData_UiTargetCount	, (UINT_32)(ONE_MSEC_COUNT * UsWaitTime)) ;
}



#if MODULE_VENDOR == 9
#define 	LOOP_NUM		2136			
#define 	LOOP_FREQ		0x00F8CCE9		
#define 	LOOP_GAIN		0x16C310E3		
#define		GAIN_GAP		(1000)			
#elif MODULE_VENDOR == 4
#define 	LOOP_NUM		2136			
#define 	LOOP_FREQ		0x00F8CCE9		
#define 	LOOP_GAIN		0x16C310E3		
#define		GAIN_GAP		(1000)			
#else	
#define 	LOOP_NUM		2136			
#define 	LOOP_FREQ		0x00F8CCE9		
#define 	LOOP_GAIN		0x16C310E3		
#define		GAIN_GAP		(1000)			
#endif	

#define 	LOOP_MAX_X		SXGAIN_LOP << 1	
#define 	LOOP_MIN_X		SXGAIN_LOP >> 1	
#define 	LOOP_MAX_Y		SYGAIN_LOP << 1	
#define 	LOOP_MIN_Y		SYGAIN_LOP >> 1	

#ifdef	SEL_CLOSED_AF
#define 	LOOP_NUM_Z		1885			
#define 	LOOP_FREQ_Z		0x0116437F		
#define 	LOOP_GAIN_Z		0x0207567A		
#define 	LOOP_MAX_Z		SZGAIN_LOP << 1	
#define 	LOOP_MIN_Z		SZGAIN_LOP >> 1	
#endif

UINT_32	LopGan( UINT_8	UcDirSel )
{
	UnllnVal		StMeasValueA , StMeasValueB ;
	INT_32			SlMeasureParameterA , SlMeasureParameterB ;
	INT_32			SlMeasureParameterNum ;
	UINT_64	UllCalculateVal ;
	UINT_32	UlReturnState ;
	UINT_16	UsSinAdr ;
	UINT_32	UlLopFreq , UlLopGain;
#if MODULE_VENDOR == 9
#elif MODULE_VENDOR == 4
#else
	UINT_32	UlReadVal;
#endif

#ifdef	SEL_CLOSED_AF
	UINT_32	UlSwitchBk ;
#endif

	SlMeasureParameterNum	=	(INT_32)LOOP_NUM ;

	if( UcDirSel == X_DIR ) {		
		SlMeasureParameterA		=	HALL_RAM_HXOUT1 ;		
		SlMeasureParameterB		=	HALL_RAM_HXLOP ;		
		RamWrite32A( HallFilterCoeffX_hxgain0 , SXGAIN_LOP ) ;
		UsSinAdr = HALL_RAM_SINDX0;
		UlLopFreq = LOOP_FREQ;
		UlLopGain = LOOP_GAIN;
	} else if( UcDirSel == Y_DIR ){						
		SlMeasureParameterA		=	HALL_RAM_HYOUT1 ;		
		SlMeasureParameterB		=	HALL_RAM_HYLOP ;		
		RamWrite32A( HallFilterCoeffY_hygain0 , SYGAIN_LOP ) ;
		UsSinAdr = HALL_RAM_SINDY0;
		UlLopFreq = LOOP_FREQ;
		UlLopGain = LOOP_GAIN;
#ifdef	SEL_CLOSED_AF
	} else {						
		SlMeasureParameterNum	=	(signed INT_32)LOOP_NUM_Z ;
		SlMeasureParameterA		=	CLAF_RAMA_AFLOP2 ;		
		SlMeasureParameterB		=	CLAF_DELAY_AFPZ0 ;		
		RamWrite32A( CLAF_Gain_afloop2 , SZGAIN_LOP ) ;
		RamRead32A( CLAF_RAMA_AFCNT , &UlSwitchBk ) ;
		RamWrite32A( CLAF_RAMA_AFCNT , UlSwitchBk & 0xffffff0f ) ;
		UsSinAdr = CLAF_RAMA_AFCNTO;
		UlLopFreq = LOOP_FREQ_Z;
		UlLopGain = LOOP_GAIN_Z;
#endif
	}

	SetSinWavGenInt();

	RamWrite32A( SinWave_Offset		,	UlLopFreq ) ;								
	RamWrite32A( SinWave_Gain		,	UlLopGain ) ;								

	RamWrite32A( SinWaveC_Regsiter	,	0x00000001 ) ;								

	SetTransDataAdr( SinWave_OutAddr	,	( UINT_32 )UsSinAdr ) ;	

	MesFil( LOOPGAIN ) ;					

#if MODULE_VENDOR == 9
#elif MODULE_VENDOR == 4
#else
	
	
	RamRead32A ( MeasureFilterB_Coeff_a1, &UlReadVal ) ;
	UlReadVal = UlReadVal * 0.7;
	RamWrite32A ( MeasureFilterB_Coeff_a1	, UlReadVal ) ;
	RamWrite32A ( MeasureFilterB_Coeff_b1	, UlReadVal ) ;
#endif

	MeasureStart( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB ) ;					

	MeasureWait() ;						

	RamRead32A( StMeasFunc_MFA_LLiAbsInteg1 		, &StMeasValueA.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFA_LLiAbsInteg1 + 4 	, &StMeasValueA.StUllnVal.UlHigVal ) ;
	RamRead32A( StMeasFunc_MFB_LLiAbsInteg2 		, &StMeasValueB.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFB_LLiAbsInteg2 + 4		, &StMeasValueB.StUllnVal.UlHigVal ) ;

	SetSinWavGenInt();		

	SetTransDataAdr( SinWave_OutAddr	,	(UINT_32)0x00000000 ) ;	
	RamWrite32A( UsSinAdr		,	0x00000000 ) ;				

	if( UcDirSel == X_DIR ) {		
		UllCalculateVal = ( StMeasValueB.UllnValue * 1000 / StMeasValueA.UllnValue ) * SXGAIN_LOP / GAIN_GAP ;
		if( UllCalculateVal > (UINT_64)0x000000007FFFFFFF )		UllCalculateVal = (UINT_64)0x000000007FFFFFFF ;
		StAdjPar.StLopGan.UlLxgVal = (UINT_32)UllCalculateVal ;
		RamWrite32A( HallFilterCoeffX_hxgain0 , StAdjPar.StLopGan.UlLxgVal ) ;
		if( UllCalculateVal > LOOP_MAX_X ){
			UlReturnState = EXE_LXADJ ;
		}else if( UllCalculateVal < LOOP_MIN_X ){
			UlReturnState = EXE_LXADJ ;
		}else{
			UlReturnState = EXE_END ;
		}

	}else if( UcDirSel == Y_DIR ){							
		UllCalculateVal = ( StMeasValueB.UllnValue * 1000 / StMeasValueA.UllnValue ) * SYGAIN_LOP / GAIN_GAP ;
		if( UllCalculateVal > (UINT_64)0x000000007FFFFFFF )		UllCalculateVal = (UINT_64)0x000000007FFFFFFF ;
		StAdjPar.StLopGan.UlLygVal = (UINT_32)UllCalculateVal ;
		RamWrite32A( HallFilterCoeffY_hygain0 , StAdjPar.StLopGan.UlLygVal ) ;
		if( UllCalculateVal > LOOP_MAX_Y ){
			UlReturnState = EXE_LYADJ ;
		}else if( UllCalculateVal < LOOP_MIN_Y ){
			UlReturnState = EXE_LYADJ ;
		}else{
			UlReturnState = EXE_END ;
		}
#ifdef	SEL_CLOSED_AF
	}else{							
		UllCalculateVal = ( StMeasValueB.UllnValue * 1000 / StMeasValueA.UllnValue ) * SZGAIN_LOP / GAIN_GAP ;
		if( UllCalculateVal > (UINT_64)0x000000007FFFFFFF )		UllCalculateVal = (UINT_64)0x000000007FFFFFFF ;
		StAdjPar.StLopGan.UlLzgVal = (UINT_32)UllCalculateVal ;
		RamWrite32A( CLAF_Gain_afloop2 , StAdjPar.StLopGan.UlLzgVal ) ;
		if( UllCalculateVal > LOOP_MAX_Z ){
			UlReturnState = EXE_LZADJ ;
		}else if( UllCalculateVal < LOOP_MIN_Z ){
			UlReturnState = EXE_LZADJ ;
		}else{
			UlReturnState = EXE_END ;
		}
		RamWrite32A( CLAF_RAMA_AFCNT , UlSwitchBk ) ;
#endif
	}

	return( UlReturnState ) ;

}




#define 	GYROF_NUM		2048			
#define 	GYROF_UPPER		0x0600			
#define 	GYROF_LOWER		0xFA00			
UINT_32	TneGvc( UINT_8	uc_mode )
{
	UINT_32	UlRsltSts;
	INT_32			SlMeasureParameterA , SlMeasureParameterB ;
	INT_32			SlMeasureParameterNum ;
	UnllnVal		StMeasValueA , StMeasValueB ;
	INT_32			SlMeasureAveValueA , SlMeasureAveValueB ;
#ifdef	SEL_SHIFT_COR
	UINT_16	UsGzoVal;
#endif	


	

	MesFil( THROUGH ) ;					

	SlMeasureParameterNum	=	GYROF_NUM ;					
#ifdef	SEL_SHIFT_COR
	if( uc_mode == 0){
#endif	
		SlMeasureParameterA		=	GYRO_RAM_GX_ADIDAT ;		
		SlMeasureParameterB		=	GYRO_RAM_GY_ADIDAT ;		
#ifdef	SEL_SHIFT_COR
	}else{
		SlMeasureParameterA		=	GYRO_ZRAM_GZ_ADIDAT ;		
		SlMeasureParameterB		=	GYRO_ZRAM_GZ_ADIDAT ;		
	}
#endif	

	MeasureStart( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB ) ;					


	MeasureWait() ;					

	RamRead32A( StMeasFunc_MFA_LLiIntegral1 		, &StMeasValueA.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFA_LLiIntegral1 + 4		, &StMeasValueA.StUllnVal.UlHigVal ) ;
	RamRead32A( StMeasFunc_MFB_LLiIntegral2 		, &StMeasValueB.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFB_LLiIntegral2 + 4		, &StMeasValueB.StUllnVal.UlHigVal ) ;

	SlMeasureAveValueA = (INT_32)( (INT_64)StMeasValueA.UllnValue / SlMeasureParameterNum ) ;
	SlMeasureAveValueB = (INT_32)( (INT_64)StMeasValueB.UllnValue / SlMeasureParameterNum ) ;

	SlMeasureAveValueA = ( SlMeasureAveValueA >> 16 ) & 0x0000FFFF ;
	SlMeasureAveValueB = ( SlMeasureAveValueB >> 16 ) & 0x0000FFFF ;


	UlRsltSts = EXE_END ;
#ifdef	SEL_SHIFT_COR
	if( uc_mode == 0){
#endif	
		StAdjPar.StGvcOff.UsGxoVal = ( UINT_16 )( SlMeasureAveValueA & 0x0000FFFF );		
		if(( (INT_16)StAdjPar.StGvcOff.UsGxoVal > (INT_16)GYROF_UPPER ) || ( (INT_16)StAdjPar.StGvcOff.UsGxoVal < (INT_16)GYROF_LOWER )){



			UlRsltSts |= EXE_GXADJ ;
		}
		RamWrite32A( GYRO_RAM_GXOFFZ , (( SlMeasureAveValueA << 16 ) & 0xFFFF0000 ) ) ;		

		StAdjPar.StGvcOff.UsGyoVal = ( UINT_16 )( SlMeasureAveValueB & 0x0000FFFF );		
		if(( (INT_16)StAdjPar.StGvcOff.UsGyoVal > (INT_16)GYROF_UPPER ) || ( (INT_16)StAdjPar.StGvcOff.UsGyoVal < (INT_16)GYROF_LOWER )){
			UlRsltSts |= EXE_GYADJ ;
		}
		RamWrite32A( GYRO_RAM_GYOFFZ , (( SlMeasureAveValueB << 16 ) & 0xFFFF0000 ) ) ;		


		RamWrite32A( GYRO_RAM_GYROX_OFFSET , 0x00000000 ) ;			
		RamWrite32A( GYRO_RAM_GYROY_OFFSET , 0x00000000 ) ;			
		RamWrite32A( GyroFilterDelayX_GXH1Z2 , 0x00000000 ) ;		
		RamWrite32A( GyroFilterDelayY_GYH1Z2 , 0x00000000 ) ;		

#ifdef	SEL_SHIFT_COR
	}else{
		UsGzoVal = ( UINT_16 )( SlMeasureAveValueA & 0x0000FFFF );		
		if(( (INT_16)UsGzoVal > (INT_16)GYROF_UPPER ) || ( (INT_16)UsGzoVal < (INT_16)GYROF_LOWER )){
			UlRsltSts |= EXE_GZADJ ;
		}
		RamWrite32A( GYRO_ZRAM_GZOFFZ , (( SlMeasureAveValueA << 16 ) & 0xFFFF0000 ) ) ;		

		RamWrite32A( GyroRAM_Z_GYRO_OFFSET , 0x00000000 ) ;			
	}
#endif	
	return( UlRsltSts );


}


#ifdef	SEL_SHIFT_COR
#define 	ACCLOF_NUM		4096				
#define		DETSENS	(float)512					
#define		divrate	2147483647.0f				
UINT_32	TneAvc( UINT_8 ucposture )
{
#if 0
	UINT_32			UlRsltSts;
	INT_32			SlMeasureParameterA , SlMeasureParameterB ;
	INT_32			SlMeasureParameterNum ;
	UnllnVal		StMeasValueA , StMeasValueB ;
	INT_32			SlMeasureAveValueA , SlMeasureAveValueB ;
	INT_32			SlMeasureRetValueX , SlMeasureRetValueY , SlMeasureRetValueZ;
	UINT_8			i , j , k;
	INT_32			mtrx[9] , imtrx[9];
	float			detA;
	INT_32			SlDiff[3] ;

	UlRsltSts = EXE_END ;
	if( ucposture < 0x7f ){
		
		for( i=0 ; i<2 ; i++ )
		{
			MesFil( THROUGH ) ;					

			SlMeasureParameterNum	=	ACCLOF_NUM ;					
			switch(i){
			case 0:
				SlMeasureParameterA		=	ACCLRAM_X_AC_ADIDAT ;			
				SlMeasureParameterB		=	ACCLRAM_Y_AC_ADIDAT ;			
				break;
			case 1:
				SlMeasureParameterA		=	ACCLRAM_Z_AC_ADIDAT ;			
				SlMeasureParameterB		=	ACCLRAM_Z_AC_ADIDAT ;			
				break;
			}

			MeasureStart( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB ) ;					

			MeasureWait() ;					

			RamRead32A( StMeasFunc_MFA_LLiIntegral1 		, &StMeasValueA.StUllnVal.UlLowVal ) ;
			RamRead32A( StMeasFunc_MFA_LLiIntegral1 + 4		, &StMeasValueA.StUllnVal.UlHigVal ) ;
			RamRead32A( StMeasFunc_MFB_LLiIntegral2 		, &StMeasValueB.StUllnVal.UlLowVal ) ;
			RamRead32A( StMeasFunc_MFB_LLiIntegral2 + 4		, &StMeasValueB.StUllnVal.UlHigVal ) ;

			SlMeasureAveValueA = (INT_32)( (INT_64)StMeasValueA.UllnValue / SlMeasureParameterNum ) ;
			SlMeasureAveValueB = (INT_32)( (INT_64)StMeasValueB.UllnValue / SlMeasureParameterNum ) ;

			switch(i){
			case 0:
				SlMeasureRetValueX = SlMeasureAveValueA ;
				SlMeasureRetValueY = SlMeasureAveValueB ;
				break;
			case 1:
				SlMeasureRetValueZ = SlMeasureAveValueA ;
				break;
			}

		}



		switch( ucposture ){
		case 0:	
			if( SlMeasureRetValueY < (INT_32)(POSTURETH_P<<16) ){
				UlRsltSts = EXE_ERR ;

			}else{
				if( abs(SlMeasureRetValueX) > ZEROG_MRGN_XY )									UlRsltSts |= EXE_GXADJ ;
				if( abs( (INT_32)(ACCL_SENS << 16) - abs(SlMeasureRetValueY)) > ZEROG_MRGN_XY )	UlRsltSts |= EXE_GYADJ ;
				if( abs(SlMeasureRetValueZ) > ZEROG_MRGN_Z )									UlRsltSts |= EXE_GZADJ ;
				if( UlRsltSts == EXE_END ){
					StPosOff.StPos.Pos[0][0] = SlMeasureRetValueX;
					StPosOff.StPos.Pos[0][1] = SlMeasureRetValueY;
					StPosOff.StPos.Pos[0][2] = SlMeasureRetValueZ;
					StPosOff.UlAclOfSt |= 0x00000001;

				}
			}
			break;
		case 1:	
			if( SlMeasureRetValueY > (INT_32)(POSTURETH_M<<16) ){
				UlRsltSts = EXE_ERR ;

			}else{
				if( abs(SlMeasureRetValueX) > ZEROG_MRGN_XY )									UlRsltSts |= EXE_GXADJ ;
				if( abs( (INT_32)(ACCL_SENS << 16) - abs(SlMeasureRetValueY)) > ZEROG_MRGN_XY )	UlRsltSts |= EXE_GYADJ ;
				if( abs(SlMeasureRetValueZ) > ZEROG_MRGN_Z )									UlRsltSts |= EXE_GZADJ ;
				if( UlRsltSts == EXE_END ){
					StPosOff.StPos.Pos[1][0] = SlMeasureRetValueX;
					StPosOff.StPos.Pos[1][1] = SlMeasureRetValueY;
					StPosOff.StPos.Pos[1][2] = SlMeasureRetValueZ;
					StPosOff.UlAclOfSt |= 0x00000002;

				}
			}
			break;
		case 2:	
			if( SlMeasureRetValueX < (INT_32)(POSTURETH_P<<16) ){
				UlRsltSts = EXE_ERR ;

			}else{
				if( abs( (INT_32)(ACCL_SENS << 16) - abs(SlMeasureRetValueX)) > ZEROG_MRGN_XY )	UlRsltSts |= EXE_GXADJ ;
				if( abs(SlMeasureRetValueY) > ZEROG_MRGN_XY )									UlRsltSts |= EXE_GYADJ ;
				if( abs(SlMeasureRetValueZ) > ZEROG_MRGN_Z )									UlRsltSts |= EXE_GZADJ ;
				if( UlRsltSts == EXE_END ){
					StPosOff.StPos.Pos[2][0] = SlMeasureRetValueX;
					StPosOff.StPos.Pos[2][1] = SlMeasureRetValueY;
					StPosOff.StPos.Pos[2][2] = SlMeasureRetValueZ;
					StPosOff.UlAclOfSt |= 0x00000004;

				}
			}
			break;
		case 3:	
			if( SlMeasureRetValueX > (INT_32)(POSTURETH_M<<16) ){
				UlRsltSts = EXE_ERR ;

			}else{
				if( abs( (INT_32)(ACCL_SENS << 16) - abs(SlMeasureRetValueX)) > ZEROG_MRGN_XY )	UlRsltSts |= EXE_GXADJ ;
				if( abs(SlMeasureRetValueY) > ZEROG_MRGN_XY )									UlRsltSts |= EXE_GYADJ ;
				if( abs(SlMeasureRetValueZ) > ZEROG_MRGN_Z )									UlRsltSts |= EXE_GZADJ ;
				if( UlRsltSts == EXE_END ){
					StPosOff.StPos.Pos[3][0] = SlMeasureRetValueX;
					StPosOff.StPos.Pos[3][1] = SlMeasureRetValueY;
					StPosOff.StPos.Pos[3][2] = SlMeasureRetValueZ;
					StPosOff.UlAclOfSt |= 0x00000008;

				}
			}
			break;
		case 4:	
			if( SlMeasureRetValueZ < (INT_32)(POSTURETH_P<<16) ){
				UlRsltSts = EXE_ERR ;

			}else{
				if( abs(SlMeasureRetValueX) > ZEROG_MRGN_XY )									UlRsltSts |= EXE_GXADJ ;
				if( abs(SlMeasureRetValueY) > ZEROG_MRGN_XY )									UlRsltSts |= EXE_GYADJ ;
				if( abs( (INT_32)(ACCL_SENS << 16) - abs(SlMeasureRetValueZ)) > ZEROG_MRGN_Z )	UlRsltSts |= EXE_GZADJ ;
				if( UlRsltSts == EXE_END ){
					StPosOff.StPos.Pos[4][0] = SlMeasureRetValueX;
					StPosOff.StPos.Pos[4][1] = SlMeasureRetValueY;
					StPosOff.StPos.Pos[4][2] = SlMeasureRetValueZ;
					StPosOff.UlAclOfSt |= 0x00000010;

				}
			}
			break;
		case 5:	
			if( SlMeasureRetValueZ > (INT_32)(POSTURETH_M<<16) ){
				UlRsltSts = EXE_ERR ;

			}else{
				if( abs(SlMeasureRetValueX) > ZEROG_MRGN_XY )									UlRsltSts |= EXE_GXADJ ;
				if( abs(SlMeasureRetValueY) > ZEROG_MRGN_XY )									UlRsltSts |= EXE_GYADJ ;
				if( abs( (INT_32)(ACCL_SENS << 16) - abs(SlMeasureRetValueZ)) > ZEROG_MRGN_Z )	UlRsltSts |= EXE_GZADJ ;
				if( UlRsltSts == EXE_END ){
					StPosOff.StPos.Pos[5][0] = SlMeasureRetValueX;
					StPosOff.StPos.Pos[5][1] = SlMeasureRetValueY;
					StPosOff.StPos.Pos[5][2] = SlMeasureRetValueZ;
					StPosOff.UlAclOfSt |= 0x00000020;

				}
			}
			break;

		case 0x10:	
			if( SlMeasureRetValueZ < (INT_32)(POSTURETH_P<<16) ){
				UlRsltSts = EXE_ERR ;

			}else{
				if( abs(SlMeasureRetValueX) > ZEROG_MRGN_XY )									UlRsltSts |= EXE_GXADJ ;
				if( abs(SlMeasureRetValueY) > ZEROG_MRGN_XY )									UlRsltSts |= EXE_GYADJ ;
				if( abs( (INT_32)(ACCL_SENS << 16) - abs(SlMeasureRetValueZ)) > ZEROG_MRGN_Z )	UlRsltSts |= EXE_GZADJ ;
				if( UlRsltSts == EXE_END ){
					StPosOff.StPos.Pos[4][0] = SlMeasureRetValueX;
					StPosOff.StPos.Pos[4][1] = SlMeasureRetValueY;
					StPosOff.StPos.Pos[4][2] = SlMeasureRetValueZ;
					StPosOff.UlAclOfSt |= 0x0000003F;


					SlDiff[0] = SlMeasureRetValueX - (INT_32)0;
					SlDiff[1] = SlMeasureRetValueY - (INT_32)0;
					SlDiff[2] = SlMeasureRetValueZ - (INT_32)(ACCL_SENS << 16);
					
					StPosOff.StPos.Pos[0][0] = (INT_32)0 + SlDiff[0];
					StPosOff.StPos.Pos[0][1] = + (INT_32)(ACCL_SENS << 16) + SlDiff[1];
					StPosOff.StPos.Pos[0][2] = (INT_32)0 + SlDiff[2];
					
					StPosOff.StPos.Pos[1][0] = (INT_32)0 + SlDiff[0];
					StPosOff.StPos.Pos[1][1] = - (INT_32)(ACCL_SENS << 16) + SlDiff[1];
					StPosOff.StPos.Pos[1][2] = (INT_32)0 + SlDiff[2];
					
					StPosOff.StPos.Pos[2][0] = + (INT_32)(ACCL_SENS << 16) + SlDiff[0];
					StPosOff.StPos.Pos[2][1] = (INT_32)0 + SlDiff[1];
					StPosOff.StPos.Pos[2][2] = (INT_32)0 + SlDiff[2];
					
					StPosOff.StPos.Pos[3][0] = - (INT_32)(ACCL_SENS << 16) + SlDiff[0];
					StPosOff.StPos.Pos[3][1] = (INT_32)0 + SlDiff[1];
					StPosOff.StPos.Pos[3][2] = (INT_32)0 + SlDiff[2];
					
					
					StPosOff.StPos.Pos[5][0] = (INT_32)0 + SlDiff[0];
					StPosOff.StPos.Pos[5][1] = (INT_32)0 + SlDiff[1];
					StPosOff.StPos.Pos[5][2] = - (INT_32)(ACCL_SENS << 16) + SlDiff[2];



		}
			}
			break;

		}
	}else{
		switch(ucposture){
		case 0x80:	
#ifdef DEBUG
#if 0
			StPosOff.StPos.Pos[0][0] = 0xffc5bb30;
			StPosOff.StPos.Pos[0][1] = 0x07fabba0;
			StPosOff.StPos.Pos[0][2] = 0xffbb3e40;
			StPosOff.StPos.Pos[1][0] = 0xffdcdbb0;
			StPosOff.StPos.Pos[1][1] = 0xf7f10220;
			StPosOff.StPos.Pos[1][2] = 0xffc82e00;
			StPosOff.StPos.Pos[2][0] = 0x07fa9730;
			StPosOff.StPos.Pos[2][1] = 0xfff16ab0;
			StPosOff.StPos.Pos[2][2] = 0xffc72c70;
			StPosOff.StPos.Pos[3][0] = 0xf7fa0c00;
			StPosOff.StPos.Pos[3][1] = 0x0016fc90;
			StPosOff.StPos.Pos[3][2] = 0xffd7c8a0;
			StPosOff.StPos.Pos[4][0] = 0xfffe9320;
			StPosOff.StPos.Pos[4][1] = 0xfff2d5a0;
			StPosOff.StPos.Pos[4][2] = 0x07d1f580;
			StPosOff.StPos.Pos[5][0] = 0xffd8a4c0;
			StPosOff.StPos.Pos[5][1] = 0xffe1f880;
			StPosOff.StPos.Pos[5][2] = 0xf7cb8bc0;
			StPosOff.UlAclOfSt = 0x3fL;
#endif

#endif 

			if(StPosOff.UlAclOfSt == 0x3fL ){
			 
				StAclVal.StAccel.SlOffsetX = ( (StPosOff.StPos.Pos[0][0] / 6) + (StPosOff.StPos.Pos[1][0] / 6) + (StPosOff.StPos.Pos[2][0] / 6)
					+ (StPosOff.StPos.Pos[3][0] / 6) + (StPosOff.StPos.Pos[4][0] / 6) + (StPosOff.StPos.Pos[5][0] / 6) ) ;
				
				StAclVal.StAccel.SlOffsetY = ( (StPosOff.StPos.Pos[0][1] / 6) + (StPosOff.StPos.Pos[1][1] / 6) + (StPosOff.StPos.Pos[2][1] / 6)
					+ (StPosOff.StPos.Pos[3][1] / 6) + (StPosOff.StPos.Pos[4][1] / 6) + (StPosOff.StPos.Pos[5][1] / 6) ) ;
				
				StAclVal.StAccel.SlOffsetZ = ( (StPosOff.StPos.Pos[0][2] / 6) + (StPosOff.StPos.Pos[1][2] / 6) + (StPosOff.StPos.Pos[2][2] / 6)
					+ (StPosOff.StPos.Pos[3][2] / 6) + (StPosOff.StPos.Pos[4][2] / 6) + (StPosOff.StPos.Pos[5][2] / 6) ) ;
#ifdef DEBUG

#endif 
				RamWrite32A( ACCLRAM_X_AC_OFFSET , StAclVal.StAccel.SlOffsetX ) ;	
				RamWrite32A( ACCLRAM_Y_AC_OFFSET , StAclVal.StAccel.SlOffsetY ) ;	
				RamWrite32A( ACCLRAM_Z_AC_OFFSET , StAclVal.StAccel.SlOffsetZ ) ;	
				for( j=0 ; j < 6 ; j++ ){
					k = 4 * j;
					RamWrite32A( AcclFilDly_X + k , 0x00000000 ) ;			
					RamWrite32A( AcclFilDly_Y + k , 0x00000000 ) ;			
					RamWrite32A( AcclFilDly_Z + k , 0x00000000 ) ;			
				}

				
				for( i=0 ; i<3 ; i++){
					mtrx[ i   ] = ( StPosOff.StPos.Pos[2][i] - StPosOff.StPos.Pos[3][i] ) / 2L;
					mtrx[ i+3 ] = ( StPosOff.StPos.Pos[0][i] - StPosOff.StPos.Pos[1][i] ) / 2L;
					mtrx[ i+6 ] = ( StPosOff.StPos.Pos[4][i] - StPosOff.StPos.Pos[5][i] ) / 2L;
				}

				detA 		=   ( (float)mtrx[0]/divrate * (float)mtrx[4]/divrate * (float)mtrx[8]/divrate
								+ (float)mtrx[3]/divrate * (float)mtrx[7]/divrate * (float)mtrx[2]/divrate
								+ (float)mtrx[6]/divrate * (float)mtrx[1]/divrate * (float)mtrx[5]/divrate
								- (float)mtrx[0]/divrate * (float)mtrx[7]/divrate * (float)mtrx[5]/divrate
								- (float)mtrx[6]/divrate * (float)mtrx[4]/divrate * (float)mtrx[2]/divrate
								- (float)mtrx[3]/divrate * (float)mtrx[1]/divrate * (float)mtrx[8]/divrate ) * DETSENS ;

				StAclVal.SlInvMatrix[0] = imtrx[0] = (INT_32)(( (float)mtrx[4]/divrate * (float)mtrx[8] - (float)mtrx[5]/divrate * (float)mtrx[7]) / detA ) ;
				StAclVal.SlInvMatrix[1] = imtrx[1] = (INT_32)(( (float)mtrx[2]/divrate * (float)mtrx[7] - (float)mtrx[1]/divrate * (float)mtrx[8]) / detA ) ;
				StAclVal.SlInvMatrix[2] = imtrx[2] = (INT_32)(( (float)mtrx[1]/divrate * (float)mtrx[5] - (float)mtrx[2]/divrate * (float)mtrx[4]) / detA ) ;
				StAclVal.SlInvMatrix[3] = imtrx[3] = (INT_32)(( (float)mtrx[5]/divrate * (float)mtrx[6] - (float)mtrx[3]/divrate * (float)mtrx[8]) / detA ) ;
				StAclVal.SlInvMatrix[4] = imtrx[4] = (INT_32)(( (float)mtrx[0]/divrate * (float)mtrx[8] - (float)mtrx[2]/divrate * (float)mtrx[6]) / detA ) ;
				StAclVal.SlInvMatrix[5] = imtrx[5] = (INT_32)(( (float)mtrx[2]/divrate * (float)mtrx[3] - (float)mtrx[0]/divrate * (float)mtrx[5]) / detA ) ;
				StAclVal.SlInvMatrix[6] = imtrx[6] = (INT_32)(( (float)mtrx[3]/divrate * (float)mtrx[7] - (float)mtrx[4]/divrate * (float)mtrx[6]) / detA ) ;
				StAclVal.SlInvMatrix[7] = imtrx[7] = (INT_32)(( (float)mtrx[1]/divrate * (float)mtrx[6] - (float)mtrx[0]/divrate * (float)mtrx[7]) / detA ) ;
				StAclVal.SlInvMatrix[8] = imtrx[8] = (INT_32)(( (float)mtrx[0]/divrate * (float)mtrx[4] - (float)mtrx[1]/divrate * (float)mtrx[3]) / detA ) ;

				for( i=0 ; i < 3 ; i++ ){
					k = 4 * i;
					RamWrite32A( AcclMatTab_X + k , imtrx[0+i] ) ;
					RamWrite32A( AcclMatTab_Y + k , imtrx[3+i] ) ;
					RamWrite32A( AcclMatTab_Z + k , imtrx[6+i] ) ;
				}
#ifdef DEBUG

#endif
			}else{
				UlRsltSts = EXE_ERR ;
			}
			break;
		case 0xFF:	
			MemClr( ( UINT_8 * )&StPosOff, sizeof( stPosOff ) ) ;	
			MemClr( ( UINT_8 * )&StAclVal, sizeof( stAclVal ) ) ;	
			break;
		}
	}
#else
	UINT_32	UlRsltSts = 0;
#endif


	return( UlRsltSts );


}
#endif	


UINT_8	RtnCen( UINT_8	UcCmdPar )
{
	UINT_8	UcSndDat = FAILURE;

	if( !UcCmdPar ){								
		RamWrite32A( CMD_RETURN_TO_CENTER , BOTH_SRV_ON ) ;
	}else if( UcCmdPar == XONLY_ON ){				
		RamWrite32A( CMD_RETURN_TO_CENTER , XAXS_SRV_ON ) ;
	}else if( UcCmdPar == YONLY_ON ){				
		RamWrite32A( CMD_RETURN_TO_CENTER , YAXS_SRV_ON ) ;
#ifdef	SEL_CLOSED_AF
	}else if( UcCmdPar == ZONLY_OFF ){				
		RamWrite32A( CMD_RETURN_TO_CENTER , ZAXS_SRV_OFF ) ;
	}else if( UcCmdPar == ZONLY_ON ){				
		RamWrite32A( CMD_RETURN_TO_CENTER , ZAXS_SRV_ON ) ;
#endif
	}else{											
		RamWrite32A( CMD_RETURN_TO_CENTER , BOTH_SRV_OFF ) ;
	}

	do {
		UcSndDat = RdStatus(1);
	} while( UcSndDat == FAILURE );

#ifdef	SEL_CLOSED_AF
	if( UcCmdPar == ZONLY_OFF ){				
		RamWrite32A( CLAF_RAMA_AFOUT		,	0x00000000 ) ;				
	}
#endif

	return( UcSndDat );
}



void	OisEna( void )
{
	UINT_8	UcStRd = 1;

	RamWrite32A( CMD_OIS_ENABLE , OIS_ENABLE ) ;
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}

}

void	OisEnaNCL( void )
{
	UINT_8	UcStRd = 1;

	RamWrite32A( CMD_OIS_ENABLE , OIS_ENA_NCL | OIS_ENABLE ) ;
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}

}

void	OisEnaDrCl( void )
{
	UINT_8	UcStRd = 1;

	RamWrite32A( CMD_OIS_ENABLE , OIS_ENA_DOF | OIS_ENABLE ) ;
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}
}

void	OisEnaDrNcl( void )
{
	UINT_8	UcStRd = 1;

	RamWrite32A( CMD_OIS_ENABLE , OIS_ENA_DOF | OIS_ENA_NCL | OIS_ENABLE ) ;
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}
}
void	OisDis( void )
{
	UINT_8	UcStRd = 1;

	RamWrite32A( CMD_OIS_ENABLE , OIS_DISABLE ) ;
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}
}

void	SscEna( void )
{
	UINT_8	UcStRd = 1;

	RamWrite32A( CMD_SSC_ENABLE , SSC_ENABLE ) ;
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}
}

void	SscDis( void )
{
	UINT_8	UcStRd = 1;

	RamWrite32A( CMD_SSC_ENABLE , SSC_DISABLE ) ;
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}
}


void	SetRec( void )
{
	UINT_8	UcStRd = 1;

	RamWrite32A( CMD_MOVE_STILL_MODE ,	MOVIE_MODE ) ;
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}
}


void	SetStill( void )
{
	UINT_8	UcStRd = 1;

	RamWrite32A( CMD_MOVE_STILL_MODE ,	STILL_MODE ) ;
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}
}

void	SetRecPreview( UINT_8 mode )
{
	UINT_8	UcStRd = 1;

	switch( mode ){
	case 0:
		RamWrite32A( CMD_MOVE_STILL_MODE ,	MOVIE_MODE ) ;
		break;
	case 1:
		RamWrite32A( CMD_MOVE_STILL_MODE ,	MOVIE_MODE1 ) ;
		break;
	case 2:
		RamWrite32A( CMD_MOVE_STILL_MODE ,	MOVIE_MODE2 ) ;
		break;
	case 3:
		RamWrite32A( CMD_MOVE_STILL_MODE ,	MOVIE_MODE3 ) ;
		break;
	}
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}
}


void	SetStillPreview( UINT_8 mode )
{
	UINT_8	UcStRd = 1;

	switch( mode ){
	case 0:
		RamWrite32A( CMD_MOVE_STILL_MODE ,	STILL_MODE ) ;
		break;
	case 1:
		RamWrite32A( CMD_MOVE_STILL_MODE ,	STILL_MODE1 ) ;
		break;
	case 2:
		RamWrite32A( CMD_MOVE_STILL_MODE ,	STILL_MODE2 ) ;
		break;
	case 3:
		RamWrite32A( CMD_MOVE_STILL_MODE ,	STILL_MODE3 ) ;
		break;
	}
	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}
}


	
	
	
	
const UINT_32	CucFreqVal[ 17 ]	= {
		0xFFFFFFFF,				
		0x0001A306,				
		0x0003460B,				
		0x0004E911,				
		0x00068C16,				
		0x00082F1C,				
		0x0009D222,				
		0x000B7527,				
		0x000D182D,				
		0x000EBB32,				
		0x00105E38,				
		0x0012013E,				
		0x0013A443,				
		0x00154749,				
		0x0016EA4E,				
		0x00188D54,				
		0x001A305A				
	} ;

void	SetSinWavePara( UINT_8 UcTableVal ,  UINT_8 UcMethodVal )
{
	UINT_32	UlFreqDat ;


	if(UcTableVal > 0x10 )
		UcTableVal = 0x10 ;			
	UlFreqDat = CucFreqVal[ UcTableVal ] ;

	if( UcMethodVal == CIRCWAVE) {
		RamWrite32A( SinWave_Phase	,	0x00000000 ) ;		
		RamWrite32A( CosWave_Phase 	,	0x20000000 );		
	}else{
		RamWrite32A( SinWave_Phase	,	0x00000000 ) ;		
		RamWrite32A( CosWave_Phase 	,	0x00000000 );		
	}


	if( UlFreqDat == 0xFFFFFFFF )			
	{
		RamWrite32A( SinWave_Offset		,	0x00000000 ) ;									
		RamWrite32A( SinWave_Phase		,	0x00000000 ) ;									

		RamWrite32A( CosWave_Offset		,	0x00000000 );									
		RamWrite32A( CosWave_Phase 		,	0x00000000 );									

		RamWrite32A( SinWaveC_Regsiter	,	0x00000000 ) ;									
		SetTransDataAdr( SinWave_OutAddr	,	0x00000000 ) ;		
		SetTransDataAdr( CosWave_OutAddr	,	0x00000000 );		
		RamWrite32A( HALL_RAM_HXOFF1		,	0x00000000 ) ;				
		RamWrite32A( HALL_RAM_HYOFF1		,	0x00000000 ) ;				
	}
	else
	{
		RamWrite32A( SinWave_Offset		,	UlFreqDat ) ;									
		RamWrite32A( CosWave_Offset		,	UlFreqDat );									

		RamWrite32A( SinWaveC_Regsiter	,	0x00000001 ) ;									
		SetTransDataAdr( SinWave_OutAddr	,	(UINT_32)HALL_RAM_HXOFF1 ) ;		
		SetTransDataAdr( CosWave_OutAddr	,	 (UINT_32)HALL_RAM_HYOFF1 );		

	}


}




void	SetPanTiltMode( UINT_8 UcPnTmod )
{
	UINT_8	UcStRd = 1;

	switch ( UcPnTmod ) {
		case OFF :
			RamWrite32A( CMD_PAN_TILT ,	PAN_TILT_OFF ) ;
			break ;
		case ON :
			RamWrite32A( CMD_PAN_TILT ,	PAN_TILT_ON ) ;
			break ;
	}

	while( UcStRd ) {
		UcStRd = RdStatus(1);
	}
}

 #ifdef	NEUTRAL_CENTER
UINT_8	TneHvc( void )
{
	UINT_8	UcRsltSts;
	INT_32			SlMeasureParameterA , SlMeasureParameterB ;
	INT_32			SlMeasureParameterNum ;
	UnllnVal		StMeasValueA , StMeasValueB ;
	INT_32			SlMeasureAveValueA , SlMeasureAveValueB ;

	RtnCen( BOTH_OFF ) ;		

	WitTim( 500 ) ;

	

	MesFil( THROUGH ) ;					

	SlMeasureParameterNum	=	64 ;		
	SlMeasureParameterA		=	(UINT_32)HALL_RAM_HXIDAT ;		
	SlMeasureParameterB		=	(UINT_32)HALL_RAM_HYIDAT ;		

	MeasureStart( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB ) ;					

	ClrMesFil();					
	SetWaitTime(50) ;

	MeasureWait() ;					

	RamRead32A( StMeasFunc_MFA_LLiIntegral1 		, &StMeasValueA.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFA_LLiIntegral1 + 4 	, &StMeasValueA.StUllnVal.UlHigVal ) ;
	RamRead32A( StMeasFunc_MFB_LLiIntegral2 		, &StMeasValueB.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFB_LLiIntegral2 + 4	, &StMeasValueB.StUllnVal.UlHigVal ) ;

	SlMeasureAveValueA = (INT_32)((( (INT_64)StMeasValueA.UllnValue * 100 ) / SlMeasureParameterNum ) / 100 ) ;
	SlMeasureAveValueB = (INT_32)((( (INT_64)StMeasValueB.UllnValue * 100 ) / SlMeasureParameterNum ) / 100 ) ;

	StAdjPar.StHalAdj.UsHlxCna = ( UINT_16 )(( SlMeasureAveValueA >> 16 ) & 0x0000FFFF );		
	StAdjPar.StHalAdj.UsHlxCen = StAdjPar.StHalAdj.UsHlxCna;											

	StAdjPar.StHalAdj.UsHlyCna = ( UINT_16 )(( SlMeasureAveValueB >> 16 ) & 0x0000FFFF );		
	StAdjPar.StHalAdj.UsHlyCen = StAdjPar.StHalAdj.UsHlyCna;											

	UcRsltSts = EXE_END ;				

	return( UcRsltSts );
}
 #endif	

 #ifdef	NEUTRAL_CENTER_FINE
void	TneFin( void )
{
	UINT_32	UlReadVal ;
	UINT_16	UsAdxOff, UsAdyOff ;
	INT_32			SlMeasureParameterNum ;
	INT_32			SlMeasureAveValueA , SlMeasureAveValueB ;
	UnllnVal		StMeasValueA , StMeasValueB ;
	UINT_32	UlMinimumValueA, UlMinimumValueB ;
	UINT_16	UsAdxMin, UsAdyMin ;
	UINT_8	UcFin ;

	
	RamRead32A( HALL_RAM_HXOFF,  &UlReadVal ) ;
	UsAdxOff = UsAdxMin = (UINT_16)( UlReadVal >> 16 ) ;

	RamRead32A( HALL_RAM_HYOFF,  &UlReadVal ) ;
	UsAdyOff = UsAdyMin = (UINT_16)( UlReadVal >> 16 ) ;

	
	RtnCen( BOTH_ON ) ;
	WitTim( TNE ) ;

	MesFil( THROUGH ) ;					

	SlMeasureParameterNum = 2000 ;

	MeasureStart( SlMeasureParameterNum , HALL_RAM_HALL_X_OUT , HALL_RAM_HALL_Y_OUT ) ;					

	MeasureWait() ;						

	RamRead32A( StMeasFunc_MFA_LLiIntegral1 	, &StMeasValueA.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFA_LLiIntegral1 + 4 , &StMeasValueA.StUllnVal.UlHigVal ) ;
	SlMeasureAveValueA = (INT_32)((( (INT_64)StMeasValueA.UllnValue * 100 ) / SlMeasureParameterNum ) / 100 ) ;

	RamRead32A( StMeasFunc_MFB_LLiIntegral2 	, &StMeasValueB.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFB_LLiIntegral2 + 4	, &StMeasValueB.StUllnVal.UlHigVal ) ;
	SlMeasureAveValueB = (INT_32)((( (INT_64)StMeasValueB.UllnValue * 100 ) / SlMeasureParameterNum ) / 100 ) ;




	UlMinimumValueA = abs(SlMeasureAveValueA) ;
	UlMinimumValueB = abs(SlMeasureAveValueB) ;
	UcFin = 0x11 ;

	while( UcFin ) {
		if( UcFin & 0x01 ) {
			if( UlMinimumValueA >= abs(SlMeasureAveValueA) ) {
				UlMinimumValueA = abs(SlMeasureAveValueA) ;
				UsAdxMin = UsAdxOff ;
				
				if( SlMeasureAveValueA > 0 )
					UsAdxOff = (INT_16)UsAdxOff + (SlMeasureAveValueA >> 17) + 1 ;
				else
					UsAdxOff = (INT_16)UsAdxOff + (SlMeasureAveValueA >> 17) - 1 ;

				RamWrite32A( HALL_RAM_HXOFF,  (UINT_32)((UsAdxOff << 16 ) & 0xFFFF0000 )) ;
			} else {
				UcFin &= 0xFE ;		
			}
		}

		if( UcFin & 0x10 ) {
			if( UlMinimumValueB >= abs(SlMeasureAveValueB) ) {
				UlMinimumValueB = abs(SlMeasureAveValueB) ;
				UsAdyMin = UsAdyOff ;
				
				if( SlMeasureAveValueB > 0 )
					UsAdyOff = (INT_16)UsAdyOff + (SlMeasureAveValueB >> 17) + 1 ;
				else
					UsAdyOff = (INT_16)UsAdyOff + (SlMeasureAveValueB >> 17) - 1 ;

				RamWrite32A( HALL_RAM_HYOFF,  (UINT_32)((UsAdyOff << 16 ) & 0xFFFF0000 )) ;
			} else {
				UcFin &= 0xEF ;		
			}
		}

		MeasureStart( SlMeasureParameterNum , HALL_RAM_HALL_X_OUT , HALL_RAM_HALL_Y_OUT ) ;					
		MeasureWait() ;						

		RamRead32A( StMeasFunc_MFA_LLiIntegral1 	, &StMeasValueA.StUllnVal.UlLowVal ) ;	
		RamRead32A( StMeasFunc_MFA_LLiIntegral1 + 4 , &StMeasValueA.StUllnVal.UlHigVal ) ;
		SlMeasureAveValueA = (INT_32)((( (INT_64)StMeasValueA.UllnValue * 100 ) / SlMeasureParameterNum ) / 100 ) ;

		RamRead32A( StMeasFunc_MFB_LLiIntegral2 	, &StMeasValueB.StUllnVal.UlLowVal ) ;	
		RamRead32A( StMeasFunc_MFB_LLiIntegral2 + 4	, &StMeasValueB.StUllnVal.UlHigVal ) ;
		SlMeasureAveValueB = (INT_32)((( (INT_64)StMeasValueB.UllnValue * 100 ) / SlMeasureParameterNum ) / 100 ) ;

	}	




	StAdjPar.StHalAdj.UsHlxCna = UsAdxMin;								
	StAdjPar.StHalAdj.UsHlxCen = StAdjPar.StHalAdj.UsHlxCna;			

	StAdjPar.StHalAdj.UsHlyCna = UsAdyMin;								
	StAdjPar.StHalAdj.UsHlyCen = StAdjPar.StHalAdj.UsHlyCna;			

	StAdjPar.StHalAdj.UsAdxOff = StAdjPar.StHalAdj.UsHlxCna  ;
	StAdjPar.StHalAdj.UsAdyOff = StAdjPar.StHalAdj.UsHlyCna  ;

	
	RtnCen( BOTH_OFF ) ;		

}
 #endif	


void	TneSltPos( UINT_8 UcPos )
{
	INT_16 SsOff = 0x0000 ;
	INT_32	SlX, SlY;


	UcPos &= 0x07 ;

	if ( UcPos ) {
		SsOff = SLT_OFFSET * (UcPos - 4);
#if 0
		SsOff = (INT_16)(SsOff / sqrt(2));		
#else
		SsOff = (INT_16)(SsOff *10 / 14);		
#endif
	}

#if 0
	if ( outX & 0x01 )	SsNvcX = -1;
	else				SsNvcX = 1;

	if ( outY & 0x01 )	SsNvcY = -1;
	else				SsNvcY = 1;

	SlX = (INT_32)((SsOff * SsNvcX) << 16);
	SlY = (INT_32)((SsOff * SsNvcY) << 16);

	if ( outX & 0x02 ) {
		
		if ( outY & 0x01 )	SsNvcX = -1;
		else				SsNvcX = 1;

		if ( outX & 0x01 )	SsNvcY = -1;
		else				SsNvcY = 1;

		SlY = (INT_32)((SsOff * SsNvcX) << 16);
		SlX = (INT_32)((SsOff * SsNvcY) << 16);
	} else {
		
		if ( outX & 0x01 )	SsNvcX = -1;
		else				SsNvcX = 1;

		if ( outY & 0x01 )	SsNvcY = -1;
		else				SsNvcY = 1;

		SlX = (INT_32)((SsOff * SsNvcX) << 16);
		SlY = (INT_32)((SsOff * SsNvcY) << 16);
	}
#else
	SsNvcX = -1;
	SsNvcY = -1;

	SlX = (INT_32)((SsOff * SsNvcX) << 16);
	SlY = (INT_32)((SsOff * SsNvcY) << 16);
#endif

	RamWrite32A( HALL_RAM_GYROX_OUT, SlX ) ;
	RamWrite32A( HALL_RAM_GYROY_OUT, SlY ) ;

}

void	TneVrtPos( UINT_8 UcPos )
{
	INT_16 SsOff = 0x0000 ;
	INT_32	SlX, SlY;


	UcPos &= 0x07 ;

	if ( UcPos ) {
		SsOff = SLT_OFFSET * (UcPos - 4);
	}

#if 0
	if ( outX & 0x02 ) {
		
		if ( outX & 0x01 )	SsNvcY = -1;
		else				SsNvcY = 1;

		SlX = (INT_32)((SsOff * SsNvcY) << 16);
		SlY = 0x00000000;
	} else {
		
		if ( outY & 0x01 )	SsNvcY = -1;
		else				SsNvcY = 1;

		SlX = 0x00000000;
		SlY = (INT_32)((SsOff * SsNvcY) << 16);
	}
#else
		SsNvcY = -1;
		SlX = 0x00000000;
		SlY = (INT_32)((SsOff * SsNvcY) << 16);
#endif

	RamWrite32A( HALL_RAM_GYROX_OUT, SlX ) ;
	RamWrite32A( HALL_RAM_GYROY_OUT, SlY ) ;
}

void	TneHrzPos( UINT_8 UcPos )
{
	INT_16 SsOff = 0x0000 ;
	INT_32	SlX, SlY;


	UcPos &= 0x07 ;

	if ( UcPos ) {
		SsOff = SLT_OFFSET * (UcPos - 4);
	}

#if 0
	if ( outX & 0x02 ) {
		
		if ( outY & 0x01 )	SsNvcX = -1;
		else				SsNvcX = 1;

		SlX = 0x00000000;
		SlY = (INT_32)((SsOff * SsNvcX) << 16);
	} else {
		
		if ( outX & 0x01 )	SsNvcX = -1;
		else				SsNvcX = 1;

		SlX = (INT_32)((SsOff * SsNvcX) << 16);
		SlY = 0x00000000;
	}
#else
		SsNvcX = -1;
		SlX = (INT_32)((SsOff * SsNvcX) << 16);
		SlY = 0x00000000;
#endif

	RamWrite32A( HALL_RAM_GYROX_OUT, SlX ) ;
	RamWrite32A( HALL_RAM_GYROY_OUT, SlY ) ;
}

void	SetSinWavGenInt( void )
{

	RamWrite32A( SinWave_Offset		,	0x00000000 ) ;		
	RamWrite32A( SinWave_Phase		,	0x60000000 ) ;		
	RamWrite32A( SinWave_Gain		,	0x00000000 ) ;		

	RamWrite32A( CosWave_Offset		,	0x00000000 );		
	RamWrite32A( CosWave_Phase 		,	0x00000000 );		
	RamWrite32A( CosWave_Gain 		,	0x00000000 );		

	RamWrite32A( SinWaveC_Regsiter	,	0x00000000 ) ;								

}


void	SetTransDataAdr( UINT_16 UsLowAddress , UINT_32 UlLowAdrBeforeTrans )
{
	UnDwdVal	StTrsVal ;

	if( UlLowAdrBeforeTrans < 0x00009000 ){
		StTrsVal.StDwdVal.UsHigVal = (UINT_16)(( UlLowAdrBeforeTrans & 0x0000F000 ) >> 8 ) ;
		StTrsVal.StDwdVal.UsLowVal = (UINT_16)( UlLowAdrBeforeTrans & 0x00000FFF ) ;
	}else{
		StTrsVal.UlDwdVal = UlLowAdrBeforeTrans ;
	}
	RamWrite32A( UsLowAddress	,	StTrsVal.UlDwdVal );

}


UINT_8	RdStatus( UINT_8 UcStBitChk )
{
	UINT_32	UlReadVal ;

	RamRead32A( CMD_READ_STATUS , &UlReadVal );
	if( UcStBitChk ){
		UlReadVal &= READ_STATUS_INI ;
	}
	if( !UlReadVal ){
		return( SUCCESS );
	}else{
		return( FAILURE );
	}
}


void	DacControl( UINT_8 UcMode, UINT_32 UiChannel, UINT_32 PuiData )
{
	UINT_32	UlAddaInt ;
	if( !UcMode ) {
		RamWrite32A( CMD_IO_ADR_ACCESS , ADDA_DASEL ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS , UiChannel ) ;
		RamWrite32A( CMD_IO_ADR_ACCESS , ADDA_DAO ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS , PuiData ) ;
		;
		;
		UlAddaInt = 0x00000040 ;
		while ( (UlAddaInt & 0x00000040) != 0 ) {
			RamWrite32A( CMD_IO_ADR_ACCESS , ADDA_ADDAINT ) ;
			RamRead32A(  CMD_IO_DAT_ACCESS , &UlAddaInt ) ;
			;
		}
	} else {
		RamWrite32A( CMD_IO_ADR_ACCESS , ADDA_DASEL ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS , UiChannel ) ;
		RamWrite32A( CMD_IO_ADR_ACCESS , ADDA_DAO ) ;
		RamRead32A(  CMD_IO_DAT_ACCESS , &PuiData ) ;
		;
		;
		UlAddaInt = 0x00000040 ;
		while ( (UlAddaInt & 0x00000040) != 0 ) {
			RamWrite32A( CMD_IO_ADR_ACCESS , ADDA_ADDAINT ) ;
			RamRead32A(  CMD_IO_DAT_ACCESS , &UlAddaInt ) ;
			;
		}
	}

	return ;
}

UINT_8	WrHallCalData( void )
{
	UINT_32	UiChkSum1,	UiChkSum2 ;
	UINT_32	UlSrvStat,	UlOisStat ;
	UINT_8 ans;
#ifdef	SEL_SHIFT_COR
	UINT_32	UlGzoff;

	RamRead32A( GYRO_ZRAM_GZOFFZ , &UlGzoff ) ;		
#endif	
	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;		
	ReadCalDataF40(UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
#ifdef	SEL_CLOSED_AF
		UlBufDat[0] &= ~( HALL_CALB_FLG | CLAF_CALB_FLG | HALL_CALB_BIT );
#else
		UlBufDat[0] &= ~( HALL_CALB_FLG | HALL_CALB_BIT );
#endif
		UlBufDat[0] |= StAdjPar.StHalAdj.UlAdjPhs ;							
		UlBufDat[ HALL_MAX_BEFORE_X	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlxMax << 16) ;		
		UlBufDat[ HALL_MIN_BEFORE_X	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlxMin << 16) ;		
		UlBufDat[ HALL_MAX_AFTER_X	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlxMxa << 16) ;		
		UlBufDat[ HALL_MIN_AFTER_X	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlxMna << 16) ;		
		UlBufDat[ HALL_MAX_BEFORE_Y	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlyMax << 16) ;		
		UlBufDat[ HALL_MIN_BEFORE_Y	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlyMin << 16) ;		
		UlBufDat[ HALL_MAX_AFTER_Y	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlyMxa << 16) ;		
		UlBufDat[ HALL_MIN_AFTER_Y	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlyMna << 16) ;		
		UlBufDat[ HALL_BIAS_DAC_X	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlxGan << 16) ;		
		UlBufDat[ HALL_OFFSET_DAC_X	 ] 	= (UINT_32)(StAdjPar.StHalAdj.UsHlxOff) ;			
		UlBufDat[ HALL_BIAS_DAC_Y	 ] 	= (UINT_32)(StAdjPar.StHalAdj.UsHlyGan << 16) ;		
		UlBufDat[ HALL_OFFSET_DAC_Y	 ] 	= (UINT_32)(StAdjPar.StHalAdj.UsHlyOff) ;			
		UlBufDat[ LOOP_GAIN_X		 ] 	= StAdjPar.StLopGan.UlLxgVal ;						
		UlBufDat[ LOOP_GAIN_Y		 ]	= StAdjPar.StLopGan.UlLygVal ;						
		UlBufDat[ MECHA_CENTER_X	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsAdxOff << 16) ;		
		UlBufDat[ MECHA_CENTER_Y	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsAdyOff << 16) ;		
		UlBufDat[ OPT_CENTER_X		 ]	= 0L;												
		UlBufDat[ OPT_CENTER_Y		 ]	= 0L;												
		UlBufDat[ GYRO_OFFSET_X		 ]	= (UINT_32)(StAdjPar.StGvcOff.UsGxoVal << 16) ;		
		UlBufDat[ GYRO_OFFSET_Y		 ]	= (UINT_32)(StAdjPar.StGvcOff.UsGyoVal << 16) ;		
#ifdef	SEL_CLOSED_AF
		UlBufDat[ AF_HALL_BIAS_DAC	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzGan << 16) ;		
		UlBufDat[ AF_HALL_OFFSET_DAC ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzOff << 16) ;		
		UlBufDat[ AF_LOOP_GAIN		 ]	= StAdjPar.StLopGan.UlLzgVal  ;						
		UlBufDat[ AF_MECHA_CENTER	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsAdzOff << 16) ;		
		UlBufDat[ AF_HALL_AMP_MAG	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzAmp << 16) ;		
		UlBufDat[ AF_HALL_MAX_BEFORE ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzMax << 16) ;		
		UlBufDat[ AF_HALL_MIN_BEFORE ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzMin << 16) ;		
		UlBufDat[ AF_HALL_MAX_AFTER	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzMxa << 16) ; 	
		UlBufDat[ AF_HALL_MIN_AFTER	 ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzMna << 16) ;		
#endif
#ifdef	SEL_SHIFT_COR
		UlBufDat[ GYRO_OFFSET_Z ] = UlGzoff ;												
#endif	

		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){

			ans = 0x10;														
		}

	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;

	return( ans );															
}


UINT_8	WrGyroGainData( void )
{
	UINT_32	UlReadVal ;
	UINT_32	UiChkSum1,	UiChkSum2 ;
	UINT_32	UlSrvStat,	UlOisStat ;
	UINT_8 ans;
	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;		
	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
		UlBufDat[0] &= ~GYRO_GAIN_FLG;										
		RamRead32A(  GyroFilterTableX_gxzoom , &UlReadVal ) ;
		UlBufDat[ GYRO_GAIN_X ] 	= UlReadVal;							
		RamRead32A(  GyroFilterTableY_gyzoom , &UlReadVal ) ;
		UlBufDat[ GYRO_GAIN_Y ] 	= UlReadVal;							
		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){

			ans = 0x10;														
		}

	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;

	return( ans );															
}


UINT_8	WrGyroAngleData( void )
{
	UINT_32	UlReadVal ;
	UINT_32	UiChkSum1,	UiChkSum2 ;
	UINT_32	UlSrvStat,	UlOisStat ;
	UINT_8	ans;
	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;													
	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
		UlReadVal = UlBufDat[0];											
		UlReadVal &= ~ANGL_CORR_FLG;
		UlBufDat[ 0 ] 	= UlReadVal;										
		RamRead32A(  GyroFilterTableX_gx45x , &UlReadVal ) ;				
		UlBufDat[ MIXING_GX45X ] 	= UlReadVal;
		RamRead32A(  GyroFilterTableX_gx45y , &UlReadVal ) ;				
		UlBufDat[ MIXING_GX45Y ] 	= UlReadVal;
		RamRead32A(  GyroFilterTableY_gy45y , &UlReadVal ) ;				
		UlBufDat[ MIXING_GY45Y ] 	= UlReadVal;
		RamRead32A(  GyroFilterTableY_gy45x , &UlReadVal ) ;				
		UlBufDat[ MIXING_GY45X ] 	= UlReadVal;
		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){

			ans = 0x10;														
		}

	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;

	return( ans );															
}


UINT_8	WrGyroOffsetData( void )
{
	UINT_32	UlFctryX, UlFctryY;
	UINT_32	UlCurrX, UlCurrY;
	UINT_32	UlGofX, UlGofY;
	UINT_32	UiChkSum1,	UiChkSum2 ;
	UINT_32	UlSrvStat,	UlOisStat ;
	UINT_8	ans;
	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;													
	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
		RamRead32A(  GYRO_RAM_GXOFFZ , &UlGofX ) ;
		RamWrite32A( StCaliData_SiGyroOffset_X ,	UlGofX ) ;

		RamRead32A(  GYRO_RAM_GYOFFZ , &UlGofY ) ;
		RamWrite32A( StCaliData_SiGyroOffset_Y ,	UlGofY ) ;

		UlCurrX		= UlBufDat[ GYRO_OFFSET_X ] ;
		UlCurrY		= UlBufDat[ GYRO_OFFSET_Y ] ;
		UlFctryX	= UlBufDat[ GYRO_FCTRY_OFST_X ] ;
		UlFctryY	= UlBufDat[ GYRO_FCTRY_OFST_Y ] ;

		if( UlFctryX == 0xFFFFFFFF )
			UlBufDat[ GYRO_FCTRY_OFST_X ] = UlCurrX ;

		if( UlFctryY == 0xFFFFFFFF )
			UlBufDat[ GYRO_FCTRY_OFST_Y ] = UlCurrY ;

		UlBufDat[ GYRO_OFFSET_X ] = UlGofX ;
		UlBufDat[ GYRO_OFFSET_Y ] = UlGofY ;

		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){

			ans = 0x10;														
		}

	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;

	return( ans );															

}

#ifdef	SEL_CLOSED_AF
UINT_8	WrCLAFData( void )
{
	UINT_32	UlReadVal ;
	UINT_32	UiChkSum1,	UiChkSum2 ;
	UINT_32	UlSrvStat,	UlOisStat ;
	UINT_8	ans;
	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;													
	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
		UlReadVal = UlBufDat[0];											
		UlReadVal &= ~CLAF_CALB_FLG;
		UlBufDat[  0 ]	= UlReadVal;										
		UlBufDat[ AF_HALL_BIAS_DAC ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzGan << 16);		
		UlBufDat[ AF_HALL_OFFSET_DAC ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzOff << 16);		
		UlBufDat[ AF_LOOP_GAIN ]		= StAdjPar.StLopGan.UlLzgVal;						
		UlBufDat[ AF_MECHA_CENTER ]		= (UINT_32)(StAdjPar.StHalAdj.UsAdzOff << 16);		
		UlBufDat[ AF_HALL_AMP_MAG ]		= (UINT_32)(StAdjPar.StHalAdj.UsHlzAmp << 16);		
		UlBufDat[ AF_HALL_MAX_BEFORE ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzMax << 16);		
		UlBufDat[ AF_HALL_MIN_BEFORE ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzMin << 16);		
		UlBufDat[ AF_HALL_MAX_AFTER ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzMxa << 16);		
		UlBufDat[ AF_HALL_MIN_AFTER ]	= (UINT_32)(StAdjPar.StHalAdj.UsHlzMna << 16);		
		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){

			ans = 0x10;														
		}

	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;

	return( ans );															
}
#endif


UINT_8	WrMixingData( void )
{
	UINT_32		UlReadVal ;
	UINT_32		UiChkSum1,	UiChkSum2 ;
	UINT_32		UlSrvStat,	UlOisStat ;
	UnDwdVal	StShift ;
	UINT_8		ans;
	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;													
	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
		UlReadVal = UlBufDat[0];											
		UlReadVal &= ~CROS_TALK_FLG;
		UlBufDat[ 0 ] 	= UlReadVal;										
		RamRead32A(  HF_hx45x , &UlReadVal ) ;
		UlBufDat[ MIXING_HX45X	 ] 	= UlReadVal;
		RamRead32A(  HF_hx45y , &UlReadVal ) ;
		UlBufDat[ MIXING_HX45Y	 ] 	= UlReadVal;
		RamRead32A(  HF_hy45y , &UlReadVal ) ;
		UlBufDat[ MIXING_HY45Y	 ] 	= UlReadVal;
		RamRead32A(  HF_hy45x , &UlReadVal ) ;
		UlBufDat[ MIXING_HY45X	 ] 	= UlReadVal;
		RamRead32A(  HF_ShiftX, &StShift.UlDwdVal ) ;
		UlBufDat[ MIXING_HXSX	 ]	= ((UINT_32)StShift.StCdwVal.UcRamVa0 << 16) | ((UINT_32)StShift.StCdwVal.UcRamVa1 << 0) ;
		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){

			ans = 0x10;														
		}

	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;

	return( ans );															
}


UINT_8	WrFstData( void )
{
	UINT_32	UlReadVal ;
	UINT_32	UiChkSum1,	UiChkSum2 ;
	UINT_32	UlSrvStat,	UlOisStat ;
	UINT_8	ans;
	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;													
	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
		UlReadVal = UlBufDat[0];											
		UlReadVal &= ~OPAF_FST_FLG;
		UlBufDat[ 0 ] 	= UlReadVal;										

		RamRead32A(  OLAF_Long_M_RRMD1 , &UlReadVal ) ;						
		UlBufDat[ AF_LONG_M_RRMD1 ] 	= UlReadVal;
		RamRead32A(  OLAF_Long_I_RRMD1 , &UlReadVal ) ;						
		UlBufDat[ AF_LONG_I_RRMD1 ] 	= UlReadVal;

		RamRead32A(  OLAF_Short_IIM_RRMD1 , &UlReadVal ) ;					
		UlBufDat[ AF_SHORT_IIM_RRMD1 ] 	= UlReadVal;
		RamRead32A(  OLAF_Short_IMI_RRMD1 , &UlReadVal ) ;					
		UlBufDat[ AF_SHORT_IMI_RRMD1 ] 	= UlReadVal;

		RamRead32A(  OLAF_Short_MIM_RRMD1 , &UlReadVal ) ;					
		UlBufDat[ AF_SHORT_MIM_RRMD1 ] 	= UlReadVal;
		RamRead32A(  OLAF_Short_MMI_RRMD1 , &UlReadVal ) ;					
		UlBufDat[ AF_SHORT_MMI_RRMD1 ] 	= UlReadVal;

		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){

			ans = 0x10;														
		}

	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;

	return( ans );															
}

UINT_8	WrMixCalData( UINT_8 UcMode, mlMixingValue *mixval )
{
	UINT_32	UlReadVal ;
	UINT_32	UiChkSum1,	UiChkSum2 ;
	UINT_32	UlSrvStat,	UlOisStat ;
	UINT_8	ans;


	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;													
	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
		UlReadVal = UlBufDat[0];											
		if( UcMode )
			UlReadVal &= ~CROS_TALK_FLG;
		else
			UlReadVal |= CROS_TALK_FLG;

		UlBufDat[ 0 ] 	= UlReadVal;										

#if 0
		if ( outX & 0x02 ) {
			
			UlBufDat[ MIXING_HXSX ] = mixval->hxsx | (((UINT_32)mixval->hysx) << 16) ;

			UlBufDat[ MIXING_HX45X ] = mixval->hy45yL * (-1) ;
			UlBufDat[ MIXING_HX45Y ] = mixval->hy45xL * (-1) ;
			UlBufDat[ MIXING_HY45Y ] = mixval->hx45xL ;
			UlBufDat[ MIXING_HY45X ] = mixval->hx45yL ;
		} else {
			
			UlBufDat[ MIXING_HXSX ] = mixval->hysx | (((UINT_32)mixval->hxsx) << 16) ;

			UlBufDat[ MIXING_HX45X ] = mixval->hx45xL ;
			UlBufDat[ MIXING_HX45Y ] = mixval->hx45yL ;
			UlBufDat[ MIXING_HY45Y ] = mixval->hy45yL * (-1) ;
			UlBufDat[ MIXING_HY45X ] = mixval->hy45xL * (-1) ;
		}
#else
		
		UlBufDat[ MIXING_HXSX ] = mixval->hysx | (((UINT_32)mixval->hxsx) << 16) ;

		UlBufDat[ MIXING_HX45X ] = mixval->hx45xL ;
		UlBufDat[ MIXING_HX45Y ] = mixval->hx45yL ;
		UlBufDat[ MIXING_HY45Y ] = mixval->hy45yL * (-1) ;
		UlBufDat[ MIXING_HY45X ] = mixval->hy45xL * (-1) ;
#endif

		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){

			ans = 0x10;														
		}

	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;

	return( ans );
}

#ifdef	SEL_SHIFT_COR
UINT_8	WrAclOffsetData( void )
{
	UINT_32	SiChkSum1,	SiChkSum2 ;
	UINT_32	UlSrvStat,	UlOisStat ;
	UINT_8 	ans;
	UINT_8	 i , j=0;
	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;		
	ReadCalDataF40(UlBufDat, &SiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
		UlBufDat[0] &= ~ACCL_OFST_FLG ;
		UlBufDat[ ACCL_OFFSET_X ] = StAclVal.StAccel.SlOffsetX;
		UlBufDat[ ACCL_OFFSET_Y ] = StAclVal.StAccel.SlOffsetY;
		UlBufDat[ ACCL_OFFSET_Z ] = StAclVal.StAccel.SlOffsetZ;
		for( i=ACCL_MTRX_0 ; i<=ACCL_MTRX_8 ; i++ ){
			UlBufDat[ i ] = StAclVal.SlInvMatrix[j];
			j++;
		}

		WriteCalDataF40( UlBufDat, &SiChkSum1 );											
		ReadCalDataF40( UlBufDat, &SiChkSum2 );											

		if(SiChkSum1 != SiChkSum2 ){

			ans = 0x10;													
		}

	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)		OisEna() ;

	return( ans );														
}
#endif	

UINT_8	ErCalData( UINT_16 UsFlag )
{
	UINT_32	UlReadVal ;
	UINT_32	UiChkSum1,	UiChkSum2 ;
	UINT_32	UlSrvStat,	UlOisStat ;
	UINT_8	ans;
	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;													
	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
		UlReadVal = UlBufDat[0];											
		
		UlReadVal |= (UINT_32)UsFlag ;

		UlBufDat[ 0 ] 	= UlReadVal ;										

		
		if ( UsFlag & HALL_CALB_FLG ) {
			UlBufDat[ HALL_MAX_BEFORE_X	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_MIN_BEFORE_X	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_MAX_AFTER_X	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_MIN_AFTER_X	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_MAX_BEFORE_Y	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_MIN_BEFORE_Y	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_MAX_AFTER_Y	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_MIN_AFTER_Y	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_BIAS_DAC_X	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_OFFSET_DAC_X	 ] 	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_BIAS_DAC_Y	 ] 	= 0xFFFFFFFF ;					
			UlBufDat[ HALL_OFFSET_DAC_Y	 ] 	= 0xFFFFFFFF ;					
			UlBufDat[ LOOP_GAIN_X		 ] 	= 0xFFFFFFFF ;					
			UlBufDat[ LOOP_GAIN_Y		 ]	= 0xFFFFFFFF ;					
			UlBufDat[ MECHA_CENTER_X	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ MECHA_CENTER_Y	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ OPT_CENTER_X		 ]	= 0xFFFFFFFF ;					
			UlBufDat[ OPT_CENTER_Y		 ]	= 0xFFFFFFFF ;					
			UlBufDat[ GYRO_OFFSET_X		 ]	= 0xFFFFFFFF ;					
			UlBufDat[ GYRO_OFFSET_Y		 ]	= 0xFFFFFFFF ;					
#ifdef	SEL_SHIFT_COR
			UlBufDat[ GYRO_OFFSET_Z		 ]	= 0xFFFFFFFF ;					
#endif	
#ifdef	SEL_CLOSED_AF
			UlBufDat[ AF_HALL_BIAS_DAC	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ AF_HALL_OFFSET_DAC ]	= 0xFFFFFFFF ;					
			UlBufDat[ AF_LOOP_GAIN		 ]	= 0xFFFFFFFF ;					
			UlBufDat[ AF_MECHA_CENTER	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ AF_HALL_AMP_MAG	 ]	= 0xFFFFFFFF ;					
			UlBufDat[ AF_HALL_MAX_BEFORE ]	= 0xFFFFFFFF ;					
			UlBufDat[ AF_HALL_MIN_BEFORE ]	= 0xFFFFFFFF ;     				
			UlBufDat[ AF_HALL_MAX_AFTER	 ]	= 0xFFFFFFFF ;     				
			UlBufDat[ AF_HALL_MIN_AFTER	 ]	= 0xFFFFFFFF ;      			
#endif
		}

		
		if ( UsFlag & GYRO_GAIN_FLG ) {
			UlBufDat[ GYRO_GAIN_X		 ]	= 0xFFFFFFFF ;					
			UlBufDat[ GYRO_GAIN_Y		 ]	= 0xFFFFFFFF ;					
		}

		
		if ( UsFlag & ANGL_CORR_FLG ) {
			UlBufDat[ MIXING_GX45X		 ] 	= 0xFFFFFFFF ;
			UlBufDat[ MIXING_GX45Y		 ] 	= 0xFFFFFFFF ;
			UlBufDat[ MIXING_GY45Y		 ] 	= 0xFFFFFFFF ;
			UlBufDat[ MIXING_GY45X		 ] 	= 0xFFFFFFFF ;
		}

	#ifdef	SEL_CLOSED_AF
		
		if ( UsFlag & CLAF_CALB_FLG ) {
			UlBufDat[ AF_HALL_BIAS_DAC	 ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_HALL_OFFSET_DAC ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_LOOP_GAIN		 ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_MECHA_CENTER	 ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_HALL_AMP_MAG	 ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_HALL_MAX_BEFORE ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_HALL_MIN_BEFORE ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_HALL_MAX_AFTER	 ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_HALL_MIN_AFTER	 ] 	= 0xFFFFFFFF ;
		}
	#else
		
		if ( UsFlag & OPAF_FST_FLG ) {
			UlBufDat[ AF_LONG_M_RRMD1	 ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_LONG_I_RRMD1	 ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_SHORT_IIM_RRMD1 ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_SHORT_IMI_RRMD1 ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_SHORT_MIM_RRMD1 ] 	= 0xFFFFFFFF ;
			UlBufDat[ AF_SHORT_MMI_RRMD1 ] 	= 0xFFFFFFFF ;
		}
	#endif

		
		if ( UsFlag & HLLN_CALB_FLG ) {
			UlBufDat[ LN_POS1			 ]	= 0xFFFFFFFF ;		
			UlBufDat[ LN_POS2			 ]	= 0xFFFFFFFF ;		
			UlBufDat[ LN_POS3			 ]	= 0xFFFFFFFF ;		
			UlBufDat[ LN_POS4			 ]	= 0xFFFFFFFF ;		
			UlBufDat[ LN_POS5			 ]	= 0xFFFFFFFF ;		
			UlBufDat[ LN_POS6			 ]	= 0xFFFFFFFF ;		
			UlBufDat[ LN_POS7			 ]	= 0xFFFFFFFF ;		
			UlBufDat[ LN_STEP			 ]	= 0xFFFFFFFF ;		
		}

		
		if ( UsFlag & CROS_TALK_FLG ) {
			UlBufDat[ MIXING_HX45X		 ] 	= 0xFFFFFFFF ;
			UlBufDat[ MIXING_HX45Y		 ] 	= 0xFFFFFFFF ;
			UlBufDat[ MIXING_HY45Y		 ] 	= 0xFFFFFFFF ;
			UlBufDat[ MIXING_HY45X		 ] 	= 0xFFFFFFFF ;
			UlBufDat[ MIXING_HXSX		 ] 	= 0xFFFFFFFF ;
		}

		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){

			ans = 0x10;														
		}

	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;

	return( ans );															
}

void	RdHallCalData( void )
{
	UnDwdVal		StReadVal ;

	RamRead32A(  StCaliData_UsCalibrationStatus, &StAdjPar.StHalAdj.UlAdjPhs ) ;

	RamRead32A( StCaliData_SiHallMax_Before_X,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlxMax = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_SiHallMin_Before_X, &StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlxMin = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_SiHallMax_After_X,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlxMxa = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_SiHallMin_After_X,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlxMna = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_SiHallMax_Before_Y, &StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlyMax = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_SiHallMin_Before_Y, &StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlyMin = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_SiHallMax_After_Y,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlyMxa = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_SiHallMin_After_Y,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlyMna = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_UiHallBias_X,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlxGan = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_UiHallOffset_X,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlxOff = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_UiHallBias_Y,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlyGan = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_UiHallOffset_Y,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsHlyOff = StReadVal.StDwdVal.UsHigVal ;

	RamRead32A( StCaliData_SiLoopGain_X,	&StAdjPar.StLopGan.UlLxgVal ) ;
	RamRead32A( StCaliData_SiLoopGain_Y,	&StAdjPar.StLopGan.UlLygVal ) ;

	RamRead32A( StCaliData_SiLensCen_Offset_X,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsAdxOff = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_SiLensCen_Offset_Y,	&StReadVal.UlDwdVal ) ;
	StAdjPar.StHalAdj.UsAdyOff = StReadVal.StDwdVal.UsHigVal ;

	RamRead32A( StCaliData_SiGyroOffset_X,		&StReadVal.UlDwdVal ) ;
	StAdjPar.StGvcOff.UsGxoVal = StReadVal.StDwdVal.UsHigVal ;
	RamRead32A( StCaliData_SiGyroOffset_Y,		&StReadVal.UlDwdVal ) ;
	StAdjPar.StGvcOff.UsGyoVal = StReadVal.StDwdVal.UsHigVal ;

}

UINT_16	TneADO( )
{
#if 0
	INT_16 iRetVal;
	UINT_16	UsSts = 0 ;
	UnDwdVal rg ;
	INT_32 limit ;
	INT_32 gxgain ;
	INT_32 gygain ;
	INT_16 gout_x_marginp ;
	INT_16 gout_x_marginm ;
	INT_16 gout_y_marginp ;
	INT_16 gout_y_marginm ;

	INT_16 x_max ;
	INT_16 x_min ;
	INT_16 x_off ;
	INT_16 y_max ;
	INT_16 y_min ;
	INT_16 y_off ;
	INT_16 x_max_after ;
	INT_16 x_min_after ;
	INT_16 y_max_after ;
	INT_16 y_min_after ;
	INT_16 gout_x ;
	INT_16 gout_y ;

	UINT_32	UiChkSum1,	UiChkSum2 ;
	UINT_32	UlSrvStat,	UlOisStat ;

	ReadCalDataF40( UlBufDat, &UiChkSum2 );

	
	RdHallCalData();

	x_max = (INT_16)StAdjPar.StHalAdj.UsHlxMxa ;
	x_min = (INT_16)StAdjPar.StHalAdj.UsHlxMna ;
	x_off = (INT_16)StAdjPar.StHalAdj.UsAdxOff ;
	y_max = (INT_16)StAdjPar.StHalAdj.UsHlyMxa ;
	y_min = (INT_16)StAdjPar.StHalAdj.UsHlyMna ;
	y_off = (INT_16)StAdjPar.StHalAdj.UsAdyOff ;

	RamRead32A( GF_LimitX_HLIMT,	&limit ) ;
	RamRead32A( StCaliData_SiGyroGain_X,	&gxgain ) ;
	RamRead32A( StCaliData_SiGyroGain_Y,	&gygain ) ;
	RamRead32A( GyroFilterShiftX,	&rg.UlDwdVal ) ;

	x_max_after = (x_max - x_off) ;
	if (x_off < 0)
	{
	    if ((0x7FFF - abs(x_max)) < abs(x_off)) x_max_after = 0x7FFF ;
	}

	x_min_after = (x_min - x_off) ;
	if (x_off > 0)
	{
	    if ((0x7FFF - abs(x_min)) < abs(x_off)) x_min_after = 0x8001 ;
	}

	y_max_after = (y_max - y_off) ;
	if (y_off < 0)
	{
	    if ((0x7FFF - abs(y_max)) < abs(y_off)) y_max_after = 0x7FFF ;
	}

	y_min_after = (y_min - y_off);
	if (y_off > 0)
	{
	    if ((0x7FFF - abs(y_min)) < abs(y_off)) y_min_after = 0x8001 ;
	}

	gout_x = (INT_16)((INT_32)(((float)gxgain / 0x7FFFFFFF) * limit * (2^rg.StCdwVal.UcRamVa1)) >> 16);
	gout_y = (INT_16)((INT_32)(((float)gygain / 0x7FFFFFFF) * limit * (2^rg.StCdwVal.UcRamVa1)) >> 16);



	gout_x_marginp = (INT_16)(gout_x + LENS_MARGIN);			
	gout_x_marginm = (INT_16)((gout_x + LENS_MARGIN) * -1);	
	gout_y_marginp = (INT_16)(gout_y + LENS_MARGIN);			
	gout_y_marginm = (INT_16)((gout_y + LENS_MARGIN) * -1);	





	
	if (x_max_after < gout_x) {
		UsSts = 1 ;
	}
	else if (y_max_after < gout_y) {
		UsSts = 2 ;
	}
	else if (x_min_after > (gout_x * -1)) {
		UsSts = 3 ;
	}
	else if (y_min_after > (gout_y * -1)) {
		UsSts = 4 ;
	}
	else {
		
		if (x_max_after < gout_x_marginp) {
			x_off -= (gout_x_marginp - x_max_after);

		}
		if (x_min_after > gout_x_marginm) {
			x_off += abs(x_min_after - gout_x_marginm);
		}
		if (y_max_after < gout_y_marginp) {
			y_off -= (gout_y_marginp - y_max_after);
		}
		if (y_min_after > gout_y_marginm) {
			y_off += abs(y_min_after - gout_y_marginm);
		}
		
		if ( (StAdjPar.StHalAdj.UsAdxOff != (UINT_16)x_off) || (StAdjPar.StHalAdj.UsAdyOff != (UINT_16)y_off) ) {
			StAdjPar.StHalAdj.UsAdxOff = x_off ;
			StAdjPar.StHalAdj.UsAdyOff = y_off ;

			RamWrite32A( StCaliData_SiLensCen_Offset_X ,	(UINT_32)(StAdjPar.StHalAdj.UsAdxOff << 16) ) ;
			RamWrite32A( StCaliData_SiLensCen_Offset_Y ,	(UINT_32)(StAdjPar.StHalAdj.UsAdyOff << 16) ) ;

			
			RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
			RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
			RtnCen( BOTH_OFF ) ;												
			iRetVal = EraseCalDataF40();
			if ( iRetVal != 0 ) return( iRetVal );

			UlBufDat[ MECHA_CENTER_X ] = (UINT_32)(StAdjPar.StHalAdj.UsAdxOff << 16) ;
			UlBufDat[ MECHA_CENTER_Y ] = (UINT_32)(StAdjPar.StHalAdj.UsAdyOff << 16) ;

			WriteCalDataF40( UlBufDat, &UiChkSum1 );							
			ReadCalDataF40( UlBufDat, &UiChkSum2 );								

			if(UiChkSum1 != UiChkSum2 ){

				iRetVal = 0x10;													
				return( iRetVal );
			}


			if( !UlSrvStat ) {
				RtnCen( BOTH_OFF ) ;
			} else if( UlSrvStat == 3 ) {
				RtnCen( BOTH_ON ) ;
			} else {
				RtnCen( UlSrvStat ) ;
			}

			if( UlOisStat != 0)               OisEna() ;

			
			x_max_after = (x_max - x_off) ;
			if (x_off < 0)
			{
			    if ((0x7FFF - abs(x_max)) < abs(x_off)) x_max_after = 0x7FFF ;
			}

			x_min_after = (x_min - x_off) ;
			if (x_off > 0)
			{
			    if ((0x7FFF - abs(x_min)) < abs(x_off)) x_min_after = 0x8001 ;
			}

			y_max_after = (y_max - y_off) ;
			if (y_off < 0)
			{
			    if ((0x7FFF - abs(y_max)) < abs(y_off)) y_max_after = 0x7FFF ;
			}

			y_min_after = (y_min - y_off);
			if (y_off > 0)
			{
			    if ((0x7FFF - abs(y_min)) < abs(y_off)) y_min_after = 0x8001 ;
			}
		}
	}

	
	
	
	if (UsSts == 0) {
		UINT_16 UsReadVal ;
		float flDistanceX, flDistanceY ;
		float flDistanceAD = SLT_OFFSET * 6 ;

		UsReadVal = abs((UlBufDat[ LN_POS7 ] >> 16) - (UlBufDat[ LN_POS1 ] >> 16)) ;
		flDistanceX = ((float)UsReadVal) / 10.0f ;

		

		UsReadVal = abs((UlBufDat[ LN_POS7 ] & 0xFFFF) - (UlBufDat[ LN_POS1 ] & 0xFFFF)) ;
		flDistanceY = ((float)UsReadVal) / 10.0f ;


		if ( (x_max_after * (flDistanceX / flDistanceAD)) < SPEC_PIXEL ) {
			
			UsSts |= 0x0100 ;
		}
		else if ( (y_max_after * (flDistanceY / flDistanceAD)) < SPEC_PIXEL ) {
			
			UsSts |= 0x0200 ;
		}
		else if ( (abs(x_min_after) * (flDistanceX / flDistanceAD)) < SPEC_PIXEL ) {
			
			UsSts |= 0x0300 ;
		}
		else if ( (abs(y_min_after) * (flDistanceY / flDistanceAD)) < SPEC_PIXEL ) {
			
			UsSts |= 0x0400 ;
		}
	}
#else
	UINT_16	UsSts = 0 ;
#endif

	return( UsSts ) ;
}


#if 0
void	SetHalLnData( UINT_16 *UsPara )
{
	UINT_8	i;
	UINT_16	UsRdAdr;

	UsRdAdr = HAL_LN_COEFAX;

	for( i=0; i<17 ; i++ ){
		RamWrite32A( UsRdAdr + (i * 4) , (UINT_32)UsPara[i*2+1] << 16 | (UINT_32)UsPara[i*2] );
	}
}
#endif

#if 0
UINT_8	WrHalLnData( UINT_8 UcMode )
{
	UINT_32		UlReadVal ;
	UINT_32		UiChkSum1,	UiChkSum2 ;
	UINT_32		UlSrvStat,	UlOisStat ;
	UINT_16		UsRdAdr;
	UnDwdVal	StRdDat[17];
	UnDwdVal	StWrDat;
	UINT_8		i;
	UnDwdVal	StShift ;
	UINT_8		ans;
	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;													
	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ){
	UlReadVal = UlBufDat[0];												
	if( UcMode ){
		UlReadVal &= ~HLLN_CALB_FLG;
	}else{
		UlReadVal |= HLLN_CALB_FLG;
	}
	UlBufDat[ 0 ] 	= UlReadVal;											

	UsRdAdr = HAL_LN_COEFAX;
	for( i=0; i<17 ; i++ ){
		RamRead32A( UsRdAdr + (i * 4) , &(StRdDat[i].UlDwdVal));
	}

	for( i=0; i<9 ; i++ ){
							
		StWrDat.UlDwdVal = (INT_32)StRdDat[i+8].StDwdVal.UsHigVal << 16 | StRdDat[i].StDwdVal.UsLowVal ;
		
		UlBufDat[ 44 + i*2 ] 	= StWrDat.UlDwdVal;
	}

	for( i=0; i<8 ; i++ ){
							
		StWrDat.UlDwdVal = (INT_32)StRdDat[i+9].StDwdVal.UsLowVal << 16 | StRdDat[i].StDwdVal.UsHigVal ;
		
		UlBufDat[ 45 + i*2 ] 	= StWrDat.UlDwdVal;
	}
		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){
			ans = 0x10;														
		}
	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;

	return( ans );															
}

#endif


UINT_8	WrLinCalData( UINT_8 UcMode, mlLinearityValue *linval )
{
#if 0
	UINT_32		UlReadVal ;
	UINT_32		UiChkSum1,	UiChkSum2 ;
	UINT_32		UlSrvStat,	UlOisStat ;
	UINT_8		ans;
	double		*pPosX, *pPosY;

	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;													

	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ) {
		UlReadVal = UlBufDat[0];											
		if( UcMode ){
			UlReadVal &= ~HLLN_CALB_FLG;
		}else{
			UlReadVal |= HLLN_CALB_FLG;
		}
		UlBufDat[ 0 ] 	= UlReadVal;										

#if 1
		pPosX = linval->positionX;
		pPosY = linval->positionY;
#else
		
		pPosX = linval->positionY;
		pPosY = linval->positionX;
#endif

#ifdef	_BIG_ENDIAN_
		UlBufDat[ LN_POS1 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS2 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS3 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS4 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS5 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS6 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS7 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
#else
		UlBufDat[ LN_POS1 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS2 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS3 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS4 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS5 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS6 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS7 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
#endif
		UlBufDat[ LN_STEP ]	= ((linval->dacY[1] - linval->dacY[0]) >> 16) | ((linval->dacX[1] - linval->dacX[0]) & 0xFFFF0000);					

		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){

			ans = 0x10;														
		}
	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;
#else
	UINT_8		ans = 0;
#endif
    
	return( ans );															
}


UINT_8	WrLinMixCalData( UINT_8 UcMode, mlMixingValue *mixval, mlLinearityValue *linval )
{
#if 0
	UINT_32		UlReadVal ;
	UINT_32		UiChkSum1,	UiChkSum2 ;
	UINT_32		UlSrvStat,	UlOisStat ;
	UINT_8		ans;
	double		*pPosX, *pPosY;



	RamRead32A( CMD_RETURN_TO_CENTER , &UlSrvStat ) ;
	RamRead32A( CMD_OIS_ENABLE , &UlOisStat ) ;
	RtnCen( BOTH_OFF ) ;													

	ReadCalDataF40( UlBufDat, &UiChkSum2 );
	ans = EraseCalDataF40();
	if ( ans == 0 ) {
		UlReadVal = UlBufDat[0];											
		if( UcMode ){
			UlReadVal &= ~(HLLN_CALB_FLG | CROS_TALK_FLG);
		}else{
			UlReadVal |= (HLLN_CALB_FLG | CROS_TALK_FLG);
		}

		UlBufDat[ 0 ] 	= UlReadVal;										

		
		
#if 0
		if ( outX & 0x02 ) {
			
			UlBufDat[ MIXING_HXSX ] = mixval->hxsx | (((UINT_32)mixval->hysx) << 16) ;

			UlBufDat[ MIXING_HX45X ] = mixval->hy45yL * (-1) ;
			UlBufDat[ MIXING_HX45Y ] = mixval->hy45xL * (-1) ;
			UlBufDat[ MIXING_HY45Y ] = mixval->hx45xL ;
			UlBufDat[ MIXING_HY45X ] = mixval->hx45yL ;
		} else {
			
			UlBufDat[ MIXING_HXSX ] = mixval->hysx | (((UINT_32)mixval->hxsx) << 16) ;

			UlBufDat[ MIXING_HX45X ] = mixval->hx45xL ;
			UlBufDat[ MIXING_HX45Y ] = mixval->hx45yL ;
			UlBufDat[ MIXING_HY45Y ] = mixval->hy45yL * (-1) ;
			UlBufDat[ MIXING_HY45X ] = mixval->hy45xL * (-1) ;
		}
#else
		
		UlBufDat[ MIXING_HXSX ] = mixval->hysx | (((UINT_32)mixval->hxsx) << 16) ;

		UlBufDat[ MIXING_HX45X ] = mixval->hx45xL ;
		UlBufDat[ MIXING_HX45Y ] = mixval->hx45yL ;
		UlBufDat[ MIXING_HY45Y ] = mixval->hy45yL * (-1) ;
		UlBufDat[ MIXING_HY45X ] = mixval->hy45xL * (-1) ;
#endif

		
		
#if 1
		pPosX = linval->positionX;
		pPosY = linval->positionY;
#else
		
		pPosX = linval->positionY;
		pPosY = linval->positionX;
#endif

#ifdef	_BIG_ENDIAN_
		UlBufDat[ LN_POS1 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS2 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS3 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS4 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS5 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS6 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS7 ]	= (UINT_32)(*pPosX * 10) | ((UINT_32)(*pPosY *10) << 16); pPosX++; pPosY++;		
#else
		UlBufDat[ LN_POS1 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS2 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS3 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS4 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS5 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS6 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
		UlBufDat[ LN_POS7 ]	= (UINT_32)(*pPosY * 10) | ((UINT_32)(*pPosX *10) << 16); pPosX++; pPosY++;		
#endif
		UlBufDat[ LN_STEP ]	= ((linval->dacY[1] - linval->dacY[0]) >> 16) | ((linval->dacX[1] - linval->dacX[0]) & 0xFFFF0000);					

#if 0
		TRACE("STEP=%d (0x%x)\n", (int)UlBufDat[ LN_STEP ], UlBufDat[ LN_STEP ] );
#endif
		WriteCalDataF40( UlBufDat, &UiChkSum1 );							
		ReadCalDataF40( UlBufDat, &UiChkSum2 );								

		if(UiChkSum1 != UiChkSum2 ){
#if 0
			TRACE("CheckSum error\n");
			TRACE("UiChkSum1 = %08X, UiChkSum2 = %08X\n",(UINT_32)UiChkSum1, (UINT_32)UiChkSum2 );
#endif
			ans = 0x10;														
		}
#if 0
		TRACE("CheckSum OK\n");
		TRACE("UiChkSum1 = %08X, UiChkSum2 = %08X\n",(UINT_32)UiChkSum1, (UINT_32)UiChkSum2 );
#endif
	}
	if( !UlSrvStat ) {
		RtnCen( BOTH_OFF ) ;
	} else if( UlSrvStat == 3 ) {
		RtnCen( BOTH_ON ) ;
	} else {
		RtnCen( UlSrvStat ) ;
	}

	if( UlOisStat != 0)               OisEna() ;
#else
	UINT_8		ans = 0;
#endif
    

	return( ans );															
}

void	OscStb( void )
{
	RamWrite32A( CMD_IO_ADR_ACCESS , STBOSCPLL ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS , OSC_STB ) ;
}

#if 0
UINT_8	GyrSlf( void )
{
	UINT_8		UcFinSts = 0 ;
	float		flGyrRltX ;
	float		flGyrRltY ;
	float		flMeasureAveValueA , flMeasureAveValueB ;
	INT_32		SlMeasureParameterNum ;
	INT_32		SlMeasureParameterA, SlMeasureParameterB ;
	UnllnVal	StMeasValueA , StMeasValueB ;
	UINT_32		UlReadVal;

	
	RamWrite32A( 0xF01D, 0x75000000 );	
	while( RdStatus( 0 ) ) ;

	RamRead32A ( 0xF01D, &UlReadVal );

	if( (UlReadVal >> 24) != 0x85 )
	{
		return	(0xFF);
	}

	
	RamWrite32A( 0xF01E, 0x1B100000 );	
	while( RdStatus( 0 ) ) ;

	MesFil( SELFTEST ) ;

	SlMeasureParameterNum	=	20 * 4;									
	SlMeasureParameterA		=	(UINT_32)GYRO_RAM_GX_ADIDAT ;			
	SlMeasureParameterB		=	(UINT_32)GYRO_RAM_GY_ADIDAT ;			

	ClrMesFil() ;														
	WitTim( 300 ) ;

	RamWrite32A( StMeasFunc_PMC_UcPhaseMesMode, 0x00000000 ) ;			

	
	MeasureStart( SlMeasureParameterNum, SlMeasureParameterA , SlMeasureParameterB ) ;
	MeasureWait() ;														


	RamRead32A( StMeasFunc_MFA_LLiIntegral1 	, &StMeasValueA.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFA_LLiIntegral1 + 4 , &StMeasValueA.StUllnVal.UlHigVal ) ;

	RamRead32A( StMeasFunc_MFB_LLiIntegral2 	, &StMeasValueB.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFB_LLiIntegral2 + 4	, &StMeasValueB.StUllnVal.UlHigVal ) ;

	flMeasureAveValueA = (float)((( (INT_64)StMeasValueA.UllnValue >> 16 ) / (float)SlMeasureParameterNum ) ) ;
	flMeasureAveValueB = (float)((( (INT_64)StMeasValueB.UllnValue >> 16 ) / (float)SlMeasureParameterNum ) ) ;

	flGyrRltX = flMeasureAveValueA / 175.0 ;	
	flGyrRltY = flMeasureAveValueB / 175.0 ;	



	if( fabs(flGyrRltX) >= 25 ){
		UcFinSts |= 0x10;
	}

	if( fabs(flGyrRltY) >= 25 ){
		UcFinSts |= 0x01;
	}

	
	RamWrite32A( 0xF01E, 0x1BDB0000 );	
	while( RdStatus( 0 ) ) ;

	ClrMesFil() ;														
	WitTim( 300 ) ;

	RamWrite32A( StMeasFunc_PMC_UcPhaseMesMode, 0x00000000 ) ;			

	
	MeasureStart( SlMeasureParameterNum, SlMeasureParameterA , SlMeasureParameterB ) ;
	MeasureWait() ;														


	RamRead32A( StMeasFunc_MFA_LLiIntegral1 	, &StMeasValueA.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFA_LLiIntegral1 + 4 , &StMeasValueA.StUllnVal.UlHigVal ) ;

	RamRead32A( StMeasFunc_MFB_LLiIntegral2 	, &StMeasValueB.StUllnVal.UlLowVal ) ;	
	RamRead32A( StMeasFunc_MFB_LLiIntegral2 + 4	, &StMeasValueB.StUllnVal.UlHigVal ) ;

	flMeasureAveValueA = (float)((( (INT_64)StMeasValueA.UllnValue >> 16 ) / (float)SlMeasureParameterNum ) ) ;
	flMeasureAveValueB = (float)((( (INT_64)StMeasValueB.UllnValue >> 16 ) / (float)SlMeasureParameterNum ) ) ;

	flGyrRltX = flMeasureAveValueA / GYRO_SENSITIVITY ;
	flGyrRltY = flMeasureAveValueB / GYRO_SENSITIVITY ;




	if( UcFinSts != 0 )	{
		
		if( fabs(flGyrRltX) >= 60){
			UcFinSts |= 0x20;
		}

		if( fabs(flGyrRltY) >= 60){
			UcFinSts |= 0x02;
		}
	} else {
		
		if( fabs(flGyrRltX) < 60){
			UcFinSts |= 0x20;
		}

		if( fabs(flGyrRltY) < 60){
			UcFinSts |= 0x02;
		}
	}

	
	RamWrite32A( 0xF01E, 0x1B180000 );	
	while( RdStatus( 0 ) ) ;


	return( UcFinSts ) ;
}
#endif

UINT_8	GyrWhoAmIRead( void )
{
	UINT_8		UcRtnVal ;
	UINT_32		UlReadVal;

	
	RamWrite32A( 0xF01D, 0x75000000 );	
	while( RdStatus( 0 ) ) ;

	RamRead32A ( 0xF01D, &UlReadVal );
	
	UcRtnVal = UlReadVal >> 24;
	
	
	return(UcRtnVal);
}

UINT_8	GyrWhoAmICheck( void )
{
	UINT_8		UcReadVal ;
	
	UcReadVal = GyrWhoAmIRead();
	
	if( UcReadVal == 0x20 ){		
		return	(FAILURE);
	}
	else{
		return	(SUCCESS);
	}
}

UINT_8	GyrIdRead( UINT_8 *UcGyroID )
{
	UINT_8		i ;
	UINT_32		UlReadVal;

	for( i=0; i<7 ; i++ ){
		
		
		RamWrite32A( 0xF01E, 0x6D000000 );
		while( RdStatus( 0 ) ) ;
		
		
		RamWrite32A( 0xF01E, 0x6E000000 | (i << 16) );
		while( RdStatus( 0 ) ) ;
		
		
		RamWrite32A( 0xF01D, 0x6F000000 );
		while( RdStatus( 0 ) ) ;
		
		
		RamRead32A ( 0xF01D, &UlReadVal );
		UcGyroID[i] = UlReadVal >> 24;
	}
	
	
	return(SUCCESS);
}

#ifdef	SEL_CLOSED_AF
UINT_32 AFHallAmp( void )
{
	INT_32		SlMeasureParameterA , SlMeasureParameterB ;
	INT_32		SlMeasureParameterNum ;
	UINT_32 		UlDatVal;
	UnllnVal	StMeasValueA ;

	SlMeasureParameterNum = 1024;													

	RtnCen( BOTH_OFF ) ;													

	SlMeasureParameterA		=	CLAF_RAMA_AFADIN ;									
	SlMeasureParameterB		=	CLAF_RAMA_AFADIN ;									

	RamWrite32A( 0x03FC ,	0x7FFFFFFF) ;											
	WitTim(500);
	MeasureStart( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB ) ;		
	MeasureWait() ;						

	RamRead32A( StMeasFunc_MFA_LLiIntegral1, &StMeasValueA.StUllnVal.UlLowVal ) ;		
	RamRead32A( StMeasFunc_MFA_LLiIntegral1+4, &StMeasValueA.StUllnVal.UlHigVal) ;		

	 UlDatVal = (UINT_32)( (INT_64)StMeasValueA.UllnValue / SlMeasureParameterNum ) ;

	RamWrite32A( MESHGH,UlDatVal) ;													
	SlMeasureParameterNum = 1024;														

	RamWrite32A( 0x03FC ,	0x80000000) ;												
	WitTim(500);
	MeasureStart( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB ) ;	
	MeasureWait() ;						

	RamRead32A( StMeasFunc_MFA_LLiIntegral1, &StMeasValueA.StUllnVal.UlLowVal ) ;		
	RamRead32A( StMeasFunc_MFA_LLiIntegral1+4, &StMeasValueA.StUllnVal.UlHigVal) ;		

	UlDatVal = (UINT_32)( (INT_64)StMeasValueA.UllnValue / SlMeasureParameterNum ) ;

	RamWrite32A( MESLOW	,UlDatVal) ;													
	RamWrite32A( 0x03FC ,	0x0) ;														

	return(( UINT_32 )0x0202);
}
#endif

#if 0
UINT_32 AFTmp25(void)
{
	INT_32		SlMeasureParameterA , SlMeasureParameterB ;
	INT_32		SlMeasureParameterNum ;
	UINT_32 		UlDatVal;
	UnllnVal	StMeasValueA ;

	SlMeasureParameterNum = 1024;													
	RtnCen( BOTH_OFF ) ;															
	SlMeasureParameterA		=	0x0620;												
	SlMeasureParameterB		=	0x0620;												

	MeasureStart( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB ) ;		
	MeasureWait() ;						

	RamRead32A( StMeasFunc_MFA_LLiIntegral1, &StMeasValueA.StUllnVal.UlLowVal ) ;		
	RamRead32A( StMeasFunc_MFA_LLiIntegral1+4, &StMeasValueA.StUllnVal.UlHigVal) ;	

	 UlDatVal = (UINT_32)( (INT_64)StMeasValueA.UllnValue / SlMeasureParameterNum ) ;


	RamWrite32A( 0x0624		,UlDatVal) ;										



	return(UlDatVal);
}

void AFMesUpDn(void)
{
	INT_32		SlMeasureParameterA , SlMeasureParameterB ;
	INT_32		SlMeasureParameterNum ;
	UINT_32 		UlDatVal;
	UnllnVal	StMeasValueA ;

	SlMeasureParameterNum = 1024;														

	RamRead32A( 0x03C0		,	( UINT_32 * )&SlMeasureParameterA ) ;					
	RamWrite32A( 0x03C0		,	SlMeasureParameterA & 0xFE) ;							

	SlMeasureParameterA		=	0x0620;													
	SlMeasureParameterB		=	0x0620;													

	RamWrite32A( 0x03FC ,	0x7FFFFFFF) ;												
	WitTim(500);
	MeasureStart( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB ) ;	
	MeasureWait() ;						

	RamRead32A( StMeasFunc_MFA_LLiIntegral1, &StMeasValueA.StUllnVal.UlLowVal ) ;		
	RamRead32A( StMeasFunc_MFA_LLiIntegral1+4, &StMeasValueA.StUllnVal.UlHigVal) ;		

	 UlDatVal = (UINT_32)( (INT_64)StMeasValueA.UllnValue / SlMeasureParameterNum ) ;

	RamWrite32A( MESHGH,UlDatVal) ;														
	SlMeasureParameterNum = 1024;														

	RamWrite32A( 0x03FC ,	0x80000000) ;												
	WitTim(500);
	MeasureStart( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB ) ;	
	MeasureWait() ;						

	RamRead32A( StMeasFunc_MFA_LLiIntegral1, &StMeasValueA.StUllnVal.UlLowVal ) ;		
	RamRead32A( StMeasFunc_MFA_LLiIntegral1+4, &StMeasValueA.StUllnVal.UlHigVal) ;		

	UlDatVal = (UINT_32)( (INT_64)StMeasValueA.UllnValue / SlMeasureParameterNum ) ;

	RamWrite32A( MESLOW	,UlDatVal) ;													
	RamWrite32A( 0x03FC ,	0x0) ;														


}
#endif

UINT_8	GyroReCalib( stReCalib * pReCalib )
{
	UINT_8	UcSndDat ;
	UINT_32	UlRcvDat ;
	UINT_32	UlGofX, UlGofY ;
	UINT_32	UiChkSum ;

	ReadCalDataF40( UlBufDat, &UiChkSum );

	
	RamWrite32A( CMD_CALIBRATION , 0x00000000 ) ;

	do {
		UcSndDat = RdStatus(1);
	} while (UcSndDat != 0);

	RamRead32A( CMD_CALIBRATION , &UlRcvDat ) ;
	UcSndDat = (unsigned char)(UlRcvDat >> 24);								

	
	if( UlBufDat[ GYRO_FCTRY_OFST_X ] == 0xFFFFFFFF )
		pReCalib->SsFctryOffX = (UlBufDat[ GYRO_OFFSET_X ] >> 16) ;
	else
		pReCalib->SsFctryOffX = (UlBufDat[ GYRO_FCTRY_OFST_X ] >> 16) ;

	if( UlBufDat[ GYRO_FCTRY_OFST_Y ] == 0xFFFFFFFF )
		pReCalib->SsFctryOffY = (UlBufDat[ GYRO_OFFSET_Y ] >> 16) ;
	else
		pReCalib->SsFctryOffY = (UlBufDat[ GYRO_FCTRY_OFST_Y ] >> 16) ;

	
	RamRead32A(  GYRO_RAM_GXOFFZ , &UlGofX ) ;
	RamRead32A(  GYRO_RAM_GYOFFZ , &UlGofY ) ;

	pReCalib->SsRecalOffX = (UlGofX >> 16) ;
	pReCalib->SsRecalOffY = (UlGofY >> 16) ;
	pReCalib->SsDiffX = pReCalib->SsFctryOffX - pReCalib->SsRecalOffX ;
	pReCalib->SsDiffY = pReCalib->SsFctryOffY - pReCalib->SsRecalOffY ;


	return( UcSndDat );
}

#if 0
void GetDir( UINT_8 *outX, UINT_8 *outY )
{
	UINT_32	UlReadVal;

	RamWrite32A( CMD_IO_ADR_ACCESS, DRVCH1SEL ) ;
	RamRead32A ( CMD_IO_DAT_ACCESS, &UlReadVal ) ;
	*outX = (UINT_8)(UlReadVal & 0xFF);

	RamWrite32A( CMD_IO_ADR_ACCESS, DRVCH2SEL ) ;
	RamRead32A ( CMD_IO_DAT_ACCESS, &UlReadVal ) ;
	*outY = (UINT_8)(UlReadVal & 0xFF);
}
#endif

UINT_32	ReadCalibID( void )
{
	UINT_32	UlCalibId;

	
	RamRead32A( SiCalID, &UlCalibId );

	return( UlCalibId );
}


UINT_8 FrqDet( void )
{
	INT_32 SlMeasureParameterA , SlMeasureParameterB ;
	INT_32 SlMeasureParameterNum ;
	UINT_32 UlXasP_P , UlYasP_P ;
#ifdef	SEL_CLOSED_AF
	UINT_32 UlAasP_P ;
#endif	

	UINT_8 UcRtnVal;

	UcRtnVal = 0;

	
	MesFil( OSCCHK ) ;													

	SlMeasureParameterNum	=	1000 ;									

	SlMeasureParameterA		=	(UINT_32)HALL_RAM_HXIDAT ;				
	SlMeasureParameterB		=	(UINT_32)HALL_RAM_HYIDAT ;				

	
	MeasureStart2( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB, 50 ) ;
	MeasureWait() ;														
	RamRead32A( StMeasFunc_MFA_UiAmp1, &UlXasP_P ) ;					
	RamRead32A( StMeasFunc_MFB_UiAmp2, &UlYasP_P ) ;					



	
	if(  UlXasP_P > ULTHDVAL ){
		UcRtnVal = 1;
	}
	
	if(  UlYasP_P > ULTHDVAL ){
		UcRtnVal |= 2;
	}

#ifdef	SEL_CLOSED_AF
	
	SlMeasureParameterA		=	(UINT_32)CLAF_RAMA_AFDEV ;		
	SlMeasureParameterB		=	(UINT_32)CLAF_RAMA_AFDEV ;		

	


	
	MeasureStart2( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB, 50 ) ;
	MeasureWait() ;														
	RamRead32A( StMeasFunc_MFA_UiAmp1, &UlAasP_P ) ;					


	
	if(  UlAasP_P > ULTHDVAL ){
		UcRtnVal |= 4;
	}

#endif	

	return(UcRtnVal);													
}

UINT_8 FrqDetReTry( void )
{
	UINT_8 UcRtnVal;
	UINT_8 UcCntVal;
	
	UcRtnVal = 0;
	
	for( UcCntVal=0; UcCntVal<3; UcCntVal++ ){
		UcRtnVal = FrqDet();
		if( UcRtnVal == 0 ){
			break;
		}
		WitTim( 500 ) ;
	}
	
	return(UcRtnVal);													
}

UINT_8 FrqDetWGyr( UINT_8 ucAxis )
{
	INT_32 SlMeasureParameterA , SlMeasureParameterB ;
	INT_32 SlMeasureParameterNum ;
	UINT_32 UlHasP_P , UlGasP_P ;

	UINT_8 UcRtnVal;

	UcRtnVal = 0;

	
	MesFil( OSCCHK ) ;													


	SlMeasureParameterNum	=	1000 ;									

	if( ucAxis == X_DIR ){
		SlMeasureParameterA		=	(UINT_32)HALL_RAM_HXOUT0 ;			
		SlMeasureParameterB		=	(UINT_32)GYRO_RAM_GX_ADIDAT ;		
	}
	else{
		SlMeasureParameterA		=	(UINT_32)HALL_RAM_HYOUT0 ;			
		SlMeasureParameterB		=	(UINT_32)GYRO_RAM_GY_ADIDAT ;		
	}

	ClrMesFil() ;														
	WitTim( 300 ) ;

	RamWrite32A( StMeasFunc_PMC_UcPhaseMesMode, 0x00000000 ) ;			

	
	MeasureStart( SlMeasureParameterNum , SlMeasureParameterA , SlMeasureParameterB ) ;
	SetWaitTime(1) ;
	MeasureWait() ;														
	RamRead32A( StMeasFunc_MFA_UiAmp1, &UlHasP_P ) ;					
	RamRead32A( StMeasFunc_MFB_UiAmp2, &UlGasP_P ) ;					

TRACE("UlHasP_P = 0x%08X\r\n", (UINT_32)UlHasP_P ) ;
TRACE("UlGasP_P = 0x%08X\r\n", (UINT_32)UlGasP_P ) ;

	WitTim( 50 ) ;
	
	
	if(  UlHasP_P > ULTHDVAL ){
		if( ucAxis == X_DIR ){
			UcRtnVal = 1;
		}
		else{
			UcRtnVal |= 2;
		}
	}
	
	return(UcRtnVal);													
}

UINT_8	 MesRam( INT_32 SlMeasureParameterA, INT_32 SlMeasureParameterB, INT_32 SlMeasureParameterNum, stMesRam* pStMesRamA, stMesRam* pStMesRamB )
{
	UnllnVal	StMeasValueA , StMeasValueB ;
	
	MesFil( THROUGH ) ;							
	
	MeasureStart2( SlMeasureParameterNum,  SlMeasureParameterA, SlMeasureParameterB, 1 ) ;		
	
	MeasureWait() ;								
	
	
	RamRead32A( StMeasFunc_MFA_SiMax1 , &(pStMesRamA->SlMeasureMaxValue) ) ;			
	RamRead32A( StMeasFunc_MFA_SiMin1 , &(pStMesRamA->SlMeasureMinValue) ) ;			
	RamRead32A( StMeasFunc_MFA_UiAmp1 , &(pStMesRamA->SlMeasureAmpValue) ) ;			
	RamRead32A( StMeasFunc_MFA_LLiIntegral1,	 &(StMeasValueA.StUllnVal.UlLowVal) ) ;	
	RamRead32A( StMeasFunc_MFA_LLiIntegral1 + 4, &(StMeasValueA.StUllnVal.UlHigVal) ) ;	
	pStMesRamA->SlMeasureAveValue = 
				(INT_32)( (INT_64)StMeasValueA.UllnValue / SlMeasureParameterNum ) ;	
	
	
	RamRead32A( StMeasFunc_MFB_SiMax2 , &(pStMesRamB->SlMeasureMaxValue) ) ;			
	RamRead32A( StMeasFunc_MFB_SiMin2 , &(pStMesRamB->SlMeasureMinValue) ) ;			
	RamRead32A( StMeasFunc_MFB_UiAmp2 , &(pStMesRamB->SlMeasureAmpValue) ) ;			
	RamRead32A( StMeasFunc_MFB_LLiIntegral2,	 &(StMeasValueB.StUllnVal.UlLowVal) ) ;	
	RamRead32A( StMeasFunc_MFB_LLiIntegral2 + 4, &(StMeasValueB.StUllnVal.UlHigVal) ) ;	
	pStMesRamB->SlMeasureAveValue = 
				(INT_32)( (INT_64)StMeasValueB.UllnValue / SlMeasureParameterNum ) ;	
	
	return( 0 );
}
