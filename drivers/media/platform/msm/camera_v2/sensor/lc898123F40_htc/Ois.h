/**
 * @brief		OIS system common header for LC898123 F40
 * 				Defines, Structures, function prototypes
 *
 * @author		Copyright (C) 2016, ON Semiconductor, all right reserved.
 *
 * @file		Ois.h
 * @date		svn:$Date:: 2016-06-22 10:57:58 +0900#$
 * @version	svn:$Revision: 59 $
 * @attention
 **/
#ifndef OIS_H_
#define OIS_H_

#if 0
typedef	signed char			 INT_8;
typedef	short				 INT_16;
typedef	long                 INT_32;
typedef	long long            INT_64;
typedef	unsigned char       UINT_8;
typedef	unsigned short      UINT_16;
typedef	unsigned long       UINT_32;
typedef	unsigned long long	UINT_64;
#else
typedef	signed char			 INT_8;
typedef	signed short	 INT_16;
typedef	long                 INT_32;
typedef	long long            INT_64;
typedef	unsigned char       UINT_8;
typedef	unsigned short      UINT_16;
typedef	unsigned int       UINT_32;
typedef	unsigned long long	UINT_64;
#endif

typedef struct {
	UINT_16				Index;
	const UINT_8*		MagicCode;
	UINT_16				SizeMagicCode;
	const UINT_8*		FromCode;
	UINT_16				SizeFromCode;
}DOWNLOAD_TBL ;

#define		USE_FRA			

#include	"OisAPI.h"
#include	"OisLc898123F40.h"

#ifdef DEBUG
#include <AT91SAM7S.h>
#include <us.h>
 #ifndef	_CMD_H_
 extern void dbg_printf(const char *, ...);
 extern void dbg_Dump(const char *, int);
 #endif
 #define TRACE(fmt, ...)		dbg_printf(fmt, ## __VA_ARGS__)
 #define TRACE_DUMP(x,y)		dbg_Dump(x,y)
#else
 #define TRACE(...)
 #define TRACE_DUMP(x,y)
#endif

 #define	MDL_VER			0x01
 #define	FW_VER			0x0E

 #define	MODULE_VENDOR	9

#define		NEUTRAL_CENTER				
#define		NEUTRAL_CENTER_FINE			
#define		SEL_SHIFT_COR				

#define	FS_FREQ			20019.53125F

#define	GYRO_SENSITIVITY	65.5		

#define		EXE_END		0x00000002L		
#define		EXE_HXADJ	0x00000006L		
#define		EXE_HYADJ	0x0000000AL		
#define		EXE_LXADJ	0x00000012L		
#define		EXE_LYADJ	0x00000022L		
#define		EXE_GXADJ	0x00000042L		
#define		EXE_GYADJ	0x00000082L		
#define		EXE_ERR		0x00000099L		
#ifdef	SEL_CLOSED_AF
 #define	EXE_HZADJ	0x00100002L		
 #define	EXE_LZADJ	0x00200002L		
#endif
#ifdef	SEL_SHIFT_COR
#define		EXE_GZADJ	0x00400002L		
#endif	


#define	SUCCESS			0x00			
#define	FAILURE			0x01			

#ifndef ON
 #define	ON				0x01		
 #define	OFF				0x00		
#endif
 #define	SPC				0x02		

#define	X_DIR			0x00			
#define	Y_DIR			0x01			
#define	Z_DIR			0x02			

#define	WPB_OFF			0x01			
#define WPB_ON			0x00			

#define		SXGAIN_LOP		0x30000000
#define		SYGAIN_LOP		0x30000000
#define		XY_BIAS			0x40000000
#define		XY_OFST			0x00000303	
#ifdef	SEL_CLOSED_AF
#define		SZGAIN_LOP		0x30000000
#define		Z_BIAS			0x40000000
#define		Z_OFST			0x00030000	
#endif

struct STFILREG {						
	UINT_16	UsRegAdd ;
	UINT_8	UcRegDat ;
} ;

struct STFILRAM {						
	UINT_16	UsRamAdd ;
	UINT_32	UlRamDat ;
} ;

struct STCMDTBL {						
	UINT_16 Cmd ;
	UINT_32 UiCmdStf ;
	void ( *UcCmdPtr )( void ) ;
} ;

#define		CMD_IO_ADR_ACCESS				0xC000				
#define		CMD_IO_DAT_ACCESS				0xD000				
#define		CMD_RETURN_TO_CENTER			0xF010				
	#define		BOTH_SRV_OFF					0x00000000			
	#define		XAXS_SRV_ON						0x00000001			
	#define		YAXS_SRV_ON						0x00000002			
	#define		BOTH_SRV_ON						0x00000003			
	#define		ZAXS_SRV_OFF					0x00000004			
	#define		ZAXS_SRV_ON						0x00000005			
#define		CMD_PAN_TILT					0xF011				
	#define		PAN_TILT_OFF					0x00000000			
	#define		PAN_TILT_ON						0x00000001			
#define		CMD_OIS_ENABLE					0xF012				
	#define		OIS_DISABLE						0x00000000			
	#define		OIS_ENABLE						0x00000001			
	#define		OIS_ENA_NCL						0x00000002			
	#define		OIS_ENA_DOF						0x00000004			
#define		CMD_MOVE_STILL_MODE				0xF013				
	#define		MOVIE_MODE						0x00000000			
	#define		STILL_MODE						0x00000001			
	#define		MOVIE_MODE1						0x00000002			
	#define		STILL_MODE1						0x00000003			
	#define		MOVIE_MODE2						0x00000004			
	#define		STILL_MODE2						0x00000005			
	#define		MOVIE_MODE3						0x00000006			
	#define		STILL_MODE3						0x00000007			
#define		CMD_CALIBRATION					0xF014				
#define		CMD_CHASE_CONFIRMATION			0xF015				
#define		CMD_GYRO_SIG_CONFIRMATION		0xF016				
#define		CMD_SSC_ENABLE					0xF01C				
	#define		SSC_DISABLE						0x00000000			
	#define		SSC_ENABLE						0x00000001			

	
	#define		HALL_CALB_FLG					0x00008000			
	#define		HALL_CALB_BIT					0x00FF00FF			
	#define		GYRO_GAIN_FLG					0x00004000			
	#define		ANGL_CORR_FLG					0x00002000			
	#define		OPAF_FST_FLG					0x00001000			
	#define		CLAF_CALB_FLG					0x00000800			
	#define		HLLN_CALB_FLG					0x00000400			
	#define		CROS_TALK_FLG					0x00000200			
	#define		ACCL_OFST_FLG					0x00000100			
#define		CMD_READ_STATUS					0xF100				

#define		READ_STATUS_INI					0x01000000

#define		STBOSCPLL						0x00D00074			
	#define		OSC_STB							0x00000002			

#define	HLXBO				0x00000001			
#define	HLYBO				0x00000002			
#define	HLAFBO				0x00000004			
#define	HLAFO				0x00000008			

typedef struct {
	INT_32				SiSampleNum ;			
	INT_32				SiSampleMax ;			

	struct {
		INT_32			SiMax1 ;				
		INT_32			SiMin1 ;				
		UINT_32	UiAmp1 ;						
		INT_64		LLiIntegral1 ;				
		INT_64		LLiAbsInteg1 ;				
		INT_32			PiMeasureRam1 ;			
	} MeasureFilterA ;

	struct {
		INT_32			SiMax2 ;				
		INT_32			SiMin2 ;				
		UINT_32	UiAmp2 ;						
		INT_64		LLiIntegral2 ;				
		INT_64		LLiAbsInteg2 ;				
		INT_32			PiMeasureRam2 ;			
	} MeasureFilterB ;
} MeasureFunction_Type ;



#ifdef _BIG_ENDIAN_
union	WRDVAL{
	INT_16	SsWrdVal ;
	UINT_16	UsWrdVal ;
	UINT_8	UcWrkVal[ 2 ] ;
	INT_8	ScWrkVal[ 2 ] ;
	struct {
		UINT_8	UcHigVal ;
		UINT_8	UcLowVal ;
	} StWrdVal ;
} ;


union	DWDVAL {
	UINT_32	UlDwdVal ;
	UINT_16	UsDwdVal[ 2 ] ;
	struct {
		UINT_16	UsHigVal ;
		UINT_16	UsLowVal ;
	} StDwdVal ;
	struct {
		UINT_8	UcRamVa3 ;
		UINT_8	UcRamVa2 ;
		UINT_8	UcRamVa1 ;
		UINT_8	UcRamVa0 ;
	} StCdwVal ;
} ;

union	ULLNVAL {
	UINT_64	UllnValue ;
	UINT_32	UlnValue[ 2 ] ;
	struct {
		UINT_32	UlHigVal ;
		UINT_32	UlLowVal ;
	} StUllnVal ;
} ;


union	FLTVAL {
	float	SfFltVal ;
	UINT_32	UlLngVal ;
	UINT_16	UsDwdVal[ 2 ] ;
	struct {
		UINT_16	UsHigVal ;
		UINT_16	UsLowVal ;
	} StFltVal ;
} ;

#else	
union	WRDVAL{
	UINT_16	UsWrdVal ;
	UINT_8	UcWrkVal[ 2 ] ;
	struct {
		UINT_8	UcLowVal ;
		UINT_8	UcHigVal ;
	} StWrdVal ;
} ;

typedef union WRDVAL	UnWrdVal ;

union	DWDVAL {
	UINT_32	UlDwdVal ;
	UINT_16	UsDwdVal[ 2 ] ;
	struct {
		UINT_16	UsLowVal ;
		UINT_16	UsHigVal ;
	} StDwdVal ;
	struct {
		UINT_8	UcRamVa0 ;
		UINT_8	UcRamVa1 ;
		UINT_8	UcRamVa2 ;
		UINT_8	UcRamVa3 ;
	} StCdwVal ;
} ;

typedef union DWDVAL	UnDwdVal;

union	ULLNVAL {
	UINT_64	UllnValue ;
	UINT_32	UlnValue[ 2 ] ;
	struct {
		UINT_32	UlLowVal ;
		UINT_32	UlHigVal ;
	} StUllnVal ;
} ;

typedef union ULLNVAL	UnllnVal;


union	FLTVAL {
	float	SfFltVal ;
	UINT_32	UlLngVal ;
	UINT_16	UsDwdVal[ 2 ] ;
	struct {
		UINT_16	UsLowVal ;
		UINT_16	UsHigVal ;
	} StFltVal ;
} ;
#endif	

typedef union WRDVAL	UnWrdVal ;
typedef union DWDVAL	UnDwdVal;
typedef union ULLNVAL	UnllnVal;
typedef union FLTVAL	UnFltVal ;


typedef struct STADJPAR {
	struct {
		UINT_32	UlAdjPhs ;				

		UINT_16	UsHlxCna ;				
		UINT_16	UsHlxMax ;				
		UINT_16	UsHlxMxa ;				
		UINT_16	UsHlxMin ;				
		UINT_16	UsHlxMna ;				
		UINT_16	UsHlxGan ;				
		UINT_16	UsHlxOff ;				
		UINT_16	UsAdxOff ;				
		UINT_16	UsHlxCen ;				

		UINT_16	UsHlyCna ;				
		UINT_16	UsHlyMax ;				
		UINT_16	UsHlyMxa ;				
		UINT_16	UsHlyMin ;				
		UINT_16	UsHlyMna ;				
		UINT_16	UsHlyGan ;				
		UINT_16	UsHlyOff ;				
		UINT_16	UsAdyOff ;				
		UINT_16	UsHlyCen ;				

#ifdef	SEL_CLOSED_AF
		UINT_16	UsHlzCna ;				
		UINT_16	UsHlzMax ;				
		UINT_16	UsHlzMxa ;				
		UINT_16	UsHlzMin ;				
		UINT_16	UsHlzMna ;				
		UINT_16	UsHlzGan ;				
		UINT_16	UsHlzOff ;				
		UINT_16	UsAdzOff ;				
		UINT_16	UsHlzCen ;				
		UINT_16	UsHlzAmp ;				
#endif
	} StHalAdj ;

	struct {
		UINT_32	UlLxgVal ;				
		UINT_32	UlLygVal ;				
#ifdef	SEL_CLOSED_AF
		UINT_32	UlLzgVal ;				
#endif
	} StLopGan ;

	struct {
		UINT_16	UsGxoVal ;				
		UINT_16	UsGyoVal ;				
		UINT_16	UsGxoSts ;				
		UINT_16	UsGyoSts ;				
	} StGvcOff ;
} stAdjPar ;

__OIS_CMD_HEADER__	stAdjPar	StAdjPar ;		

typedef struct STHALLINEAR {
	UINT_16	XCoefA[6] ;
	UINT_16	XCoefB[6] ;
	UINT_16	XZone[5] ;
	UINT_16	YCoefA[6] ;
	UINT_16	YCoefB[6] ;
	UINT_16	YZone[5] ;
} stHalLinear ;

typedef struct STPOSOFF {
	struct {
		INT_32	Pos[6][3];
	} StPos;
	UINT_32		UlAclOfSt ;				

} stPosOff ;

__OIS_CMD_HEADER__	stPosOff	StPosOff ;				

typedef struct STACLVAL {
	struct {
		INT_32	SlOffsetX ;
		INT_32	SlOffsetY ;
		INT_32	SlOffsetZ ;
	} StAccel ;

	INT_32	SlInvMatrix[9] ;

} stAclVal ;

__OIS_CMD_HEADER__	stAclVal	StAclVal ;				


#define		BOTH_ON			0x00
#define		XONLY_ON		0x01
#define		YONLY_ON		0x02
#define		BOTH_OFF		0x03
#define		ZONLY_OFF		0x04
#define		ZONLY_ON		0x05
#define		SINEWAVE		0
#define		XHALWAVE		1
#define		YHALWAVE		2
#define		ZHALWAVE		3
#define		XACTTEST		10
#define		YACTTEST		11
#define		CIRCWAVE		255
#define		HALL_H_VAL		0x3F800000		
#define		OFFDAC_8BIT		0				
#define		OFFDAC_3BIT		1				
#define		PTP_BEFORE		0
#define		PTP_AFTER		1
#define		PTP_ACCEPT		2
#define		ACT_CHK_LVL		0x33320000		
#define		ACT_CHK_FRQ		0x00068C16		
#define		ACT_CHK_NUM		5005			
#define		ACT_THR			0x0A3D0000		
#define		GEA_DIF_HIG		0x0057			
#define		GEA_DIF_LOW		0x0001
#define		GEA_MAX_LVL		0x0A41			
#define		GEA_MIN_LVL		0x1482			
#define		GEA_MINMAX_MODE	0x00			
#define		GEA_MEAN_MODE	0x01			

#ifdef		USE_FRA
 #include	"OisFRA.h"
#endif

#ifdef	SEL_SHIFT_COR

#define		ZEROG_MRGN_Z	(204 << 16)			
#define		ZEROG_MRGN_XY	(204 << 16)			

#define		ACCL_SENS		2048
#endif	

#endif 
