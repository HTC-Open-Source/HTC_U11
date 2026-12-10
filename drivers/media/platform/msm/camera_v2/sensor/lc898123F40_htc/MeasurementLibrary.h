#ifndef MEASUREMENT_LIBRARY_H_
#define MEASUREMENT_LIBRARY_H_


struct tagMlMixingValue
{
	double	radianX;
	double	radianY;

	double	hx45x;
	double	hy45x;
	double	hy45y;
	double	hx45y;

	UINT_8	hxsx;
	UINT_8	hysx;

	INT_32	hx45xL;		
	INT_32	hy45xL;		
	INT_32	hy45yL;		
	INT_32	hx45yL;		
};
typedef	struct tagMlMixingValue		mlMixingValue;

struct tagMlLinearityValue
{
	INT_32	measurecount;	
	UINT_32	*dacX;			
	UINT_32	*dacY;			

	double	*positionX;
	double	*positionY;
	UINT_16	*thresholdX;
	UINT_16	*thresholdY;

	UINT_32	*coefAXL;		
	UINT_32	*coefBXL;		
	UINT_32	*coefAYL;		
	UINT_32	*coefBYL;		
};
typedef	struct tagMlLinearityValue		mlLinearityValue;


enum tagErrorCode
{
	
	ML_OK,

	
	ML_MEMORY_ERROR,
	
	ML_ARGUMENT_ERROR,
	
	ML_ARGUMENT_NULL_ERROR,

	
	ML_DIRECTORY_NOT_EXIST_ERROR,
	
	ML_FILE_NOT_EXIST_ERROR,
	
	ML_FILE_IO_ERROR,
	
	ML_UNDETECTED_MARK_ERROR,
	
	ML_MULTIPLEX_DETECTION_MARK_ERROR,
	
	ML_NOT_EXECUTABLE,

	
	ML_THERE_UNANALYZED_IMAGE_ERROR,

	
	ML_ERROR,
};

typedef	enum tagErrorCode	mlErrorCode;

#endif 
