/**
 * @brief		OIS system header for LC898123
 * 				API List for customers
 *
 * @author		Copyright (C) 2015, ON Semiconductor, all right reserved.
 *
 * @file		OisAPI.h
 * @date		svn:$Date:: 2016-06-17 16:42:32 +0900#$
 * @version		svn:$Revision: 54 $
 * @attention
 **/
#ifndef OISAPI_H_
#define OISAPI_H_
#include	"MeasurementLibrary.h"

#include	"Ois.h"

#ifdef	__OISCMD__
	#define	__OIS_CMD_HEADER__
#else
	#define	__OIS_CMD_HEADER__		extern
#endif

#ifdef	__OISFLSH__
	#define	__OIS_FLSH_HEADER__
#else
	#define	__OIS_FLSH_HEADER__		extern
#endif

#define			__OIS_MODULE_CALIBRATION__		


typedef struct STRECALIB {
	INT_16	SsFctryOffX ;
	INT_16	SsFctryOffY ;
	INT_16	SsRecalOffX ;
	INT_16	SsRecalOffY ;
	INT_16	SsDiffX ;
	INT_16	SsDiffY ;
} stReCalib ;

typedef struct STMESRAM {
	INT_32	SlMeasureMaxValue ;
	INT_32	SlMeasureMinValue ;
	INT_32	SlMeasureAmpValue ;
	INT_32	SlMeasureAveValue ;
} stMesRam ;									

__OIS_CMD_HEADER__	UINT_8	RdStatus( UINT_8 ) ;						
__OIS_CMD_HEADER__	void	OisEna( void ) ;						
__OIS_CMD_HEADER__	void	OisDis( void ) ;						

__OIS_CMD_HEADER__	UINT_8	RtnCen( UINT_8 ) ;						
__OIS_CMD_HEADER__	void	OisEnaNCL( void ) ;						
__OIS_CMD_HEADER__	void	OisEnaDrCl( void ) ;					
__OIS_CMD_HEADER__	void	OisEnaDrNcl( void ) ;					
__OIS_CMD_HEADER__	void	SetRec( void ) ;						
__OIS_CMD_HEADER__	void	SetStill( void ) ;						

__OIS_CMD_HEADER__	void	SetPanTiltMode( UINT_8 ) ;				

__OIS_CMD_HEADER__	UINT_8	RunHea( void ) ;						
__OIS_CMD_HEADER__	UINT_8	RunGea( void ) ;						
__OIS_CMD_HEADER__	UINT_8	RunGea2( UINT_8 ) ;						


__OIS_CMD_HEADER__	void	OscStb( void );							
__OIS_CMD_HEADER__	UINT_8	GyroReCalib( stReCalib * ) ;			
__OIS_CMD_HEADER__	UINT_32	ReadCalibID( void ) ;					

__OIS_CMD_HEADER__	UINT_8	GyrWhoAmIRead( void ) ;					
__OIS_CMD_HEADER__	UINT_8	GyrWhoAmICheck( void ) ;				
__OIS_CMD_HEADER__	UINT_8	GyrIdRead( UINT_8 * ) ;					

__OIS_CMD_HEADER__	UINT_8	MesRam( INT_32 , INT_32 , INT_32 , stMesRam* , stMesRam* );

#ifdef	__OIS_MODULE_CALIBRATION__

 
 #ifdef	__OIS_CLOSED_AF__
 __OIS_CMD_HEADER__	UINT_32	TneRunA( void ) ;						
 __OIS_CMD_HEADER__	UINT_32	AFHallAmp( void ) ;

 #else
 __OIS_CMD_HEADER__	UINT_32	TneRun( void );							
 #endif

 __OIS_CMD_HEADER__	void	TneSltPos( UINT_8 ) ;					
 __OIS_CMD_HEADER__	void	TneVrtPos( UINT_8 ) ;					
 __OIS_CMD_HEADER__ void	TneHrzPos( UINT_8 ) ;					
 __OIS_CMD_HEADER__ UINT_16	TneADO( void ) ;						
 __OIS_CMD_HEADER__ UINT_32	TneAvc( UINT_8 ) ;						
 __OIS_CMD_HEADER__	UINT_8	FrqDet( void ) ;						
 __OIS_CMD_HEADER__	UINT_8	FrqDetReTry( void ) ;					
 __OIS_CMD_HEADER__	UINT_8	FrqDetWGyr( UINT_8 ) ;					

 __OIS_CMD_HEADER__	UINT_8	WrHallCalData( void ) ;					
 __OIS_CMD_HEADER__	UINT_8	WrGyroGainData( void ) ;				
 __OIS_CMD_HEADER__	UINT_8	WrGyroAngleData( void ) ;				
 __OIS_CMD_HEADER__	UINT_8	WrCLAFData( void ) ;					
 __OIS_CMD_HEADER__	UINT_8	WrMixingData( void ) ;					
 __OIS_CMD_HEADER__	UINT_8	WrFstData( void ) ;						
 __OIS_CMD_HEADER__	UINT_8	WrMixCalData( UINT_8, mlMixingValue * ) ;
 __OIS_CMD_HEADER__	UINT_8	WrGyroOffsetData( void ) ;

 #ifdef	HF_LINEAR_ENA
 #endif	

 #ifdef	HF_MIXING_ENA
 __OIS_CMD_HEADER__	INT_8	WrMixCalData( UINT_8, mlMixingValue * ) ;
 #endif	
 __OIS_CMD_HEADER__	UINT_8	WrAclOffsetData( void ) ;				

 __OIS_CMD_HEADER__	UINT_8	WrLinCalData( UINT_8, mlLinearityValue * ) ;
 __OIS_CMD_HEADER__	UINT_8	WrLinMixCalData( UINT_8, mlMixingValue *, mlLinearityValue * ) ;
 __OIS_CMD_HEADER__	UINT_8	ErCalData( UINT_16 ) ;

 
 __OIS_FLSH_HEADER__	UINT_8	ReadWPB( void ) ;						
 __OIS_FLSH_HEADER__	UINT_8	UnlockCodeSet( void ) ;					
 __OIS_FLSH_HEADER__	UINT_8	UnlockCodeClear(void) ;					
 __OIS_FLSH_HEADER__	void	FlashByteRead( UINT_32, UINT_8 *, UINT_8 ) ;
 __OIS_FLSH_HEADER__	void	FlashSectorRead( UINT_32, UINT_8 * ) ;
 __OIS_FLSH_HEADER__	UINT_8	FlashInt32Write( UINT_32, UINT_32 *, UINT_8 ) ;

 __OIS_FLSH_HEADER__	UINT_8	FlashBlockErase( UINT_32 ) ;
 __OIS_FLSH_HEADER__	UINT_8	FlashSectorErase( UINT_32 ) ;
 __OIS_FLSH_HEADER__	UINT_8	FlashSectorWrite( UINT_32, UINT_8 * ) ;
 __OIS_FLSH_HEADER__	UINT_8	FlashProtectStatus( void ) ;

 __OIS_FLSH_HEADER__	UINT_8	FlashDownload( UINT_8, UINT_8 , UINT_8 ) ;
 __OIS_FLSH_HEADER__	UINT_8	FlashUpdateF40( UINT_8, DOWNLOAD_TBL * ) ;			
 __OIS_FLSH_HEADER__	UINT_8	EraseCalDataF40( void ) ;				
 __OIS_FLSH_HEADER__	void	ReadCalDataF40( UINT_32 *, UINT_32 * ) ;	
 __OIS_FLSH_HEADER__	UINT_8	WriteCalDataF40( UINT_32 *, UINT_32 * ) ;	
 __OIS_FLSH_HEADER__	void	CalcChecksum( const UINT_8 *, UINT_32, UINT_32 *, UINT_32 * ) ;
 __OIS_FLSH_HEADER__	void	CalcBlockChksum( UINT_8, UINT_32 *, UINT_32 * );

 
 __OIS_FLSH_HEADER__	UINT_8	FlashSectorRead_Burst( UINT_32, UINT_8 *, UINT_8 ) ;
 __OIS_FLSH_HEADER__	UINT_8	FlashSectorWrite_Burst( UINT_32, UINT_8 *, UINT_8 ) ;
 
 __OIS_FLSH_HEADER__	void	FlashSectorRead_htc( UINT_32, UINT_8 *, UINT_32 ) ;
 

#endif	

#endif 
