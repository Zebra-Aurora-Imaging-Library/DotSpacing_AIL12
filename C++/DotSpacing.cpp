///////////////////////////////////////////////////////////////////////////////
// Aurora Imaging Library
// Filename:    DotSpacing.cpp
//
// Description: This program contains an example of setting the dot spacing in matrix code
//              type using the Code Reader module.
//              See the PrintHeader() function below for detailed description.
//
// © 1992-2026 Zebra Technologies Corp. and/or its affiliates
// All Rights Reserved
///////////////////////////////////////////////////////////////////////////////

#include <AIL.h>

//****************************************************************************
// Example description.
//****************************************************************************
void PrintHeader()   
   {
   MosPrintf(AIL_TEXT("[EXAMPLE NAME]\n"));
   MosPrintf(AIL_TEXT("DotSpacing\n\n"));

   MosPrintf(AIL_TEXT("[SYNOPSIS]\n"));
   MosPrintf(AIL_TEXT("This program illustrates the use of the dot spacing setting to read a \n"));
   MosPrintf(AIL_TEXT("dot-printed DataMatrix code.\n\n"));

   MosPrintf(AIL_TEXT("[MODULES USED]\n"));
   MosPrintf(AIL_TEXT("Modules used: application, system, display, buffer, graphic, code.\n\n"));

   MosPrintf(AIL_TEXT("Press any key to read the datamatrix in the target image, using \n"));
   MosPrintf(AIL_TEXT("default settings.\n\n"));
   MosGetch();
   }

// Code image.
#define IMAGE_FILE                    M_IMAGE_PATH AIL_TEXT("CodeDotSpacing/DotDataMatrix.mim")

// Functions declarations.
void DotSpacing(AIL_ID AilSystem, AIL_ID AilSrcImage, AIL_ID AilDisplay, AIL_INT CodeType);


//*****************************************************************************
// Main.
//*****************************************************************************
int MosMain(void)
   {
   AIL_ID      AilApplication,        // Application identifier.
               AilSystem,             // System identifier.     
               AilDisplay;            // Display identifier.    

   // Allocate objects.
   MappAlloc(M_NULL, M_DEFAULT, &AilApplication);
   MsysAlloc(M_DEFAULT, M_SYSTEM_HOST, M_DEFAULT, M_DEFAULT, &AilSystem);
   MdispAlloc(AilSystem, M_DEFAULT, AIL_TEXT("M_DEFAULT"), M_WINDOWED, &AilDisplay);

   // Print Header.
   PrintHeader();

   //*******************
   // DOT SPACING:
   //*******************
   // Restore source image into an automatically allocated image buffer.
   AIL_ID AilSrcImage;
   MbufRestore(IMAGE_FILE, AilSystem, &AilSrcImage);

   DotSpacing(AilSystem, AilSrcImage, AilDisplay, M_DATAMATRIX);

   // Free source image.
   MbufFree(AilSrcImage);

   // Free other allocations.
   MdispFree(AilDisplay);
   MsysFree(AilSystem);
   MappFree(AilApplication);

   return 0;
   }

void DotSpacing(AIL_ID AilSystem, AIL_ID AilSrcImage, AIL_ID AilDisplay, AIL_INT CodeType)
   {
   // Allocate a display buffers and show the source image.
   AIL_ID AilDisplayImage;
   MbufAlloc2d(AilSystem, 
               MbufInquire(AilSrcImage, M_SIZE_X, M_NULL),
               MbufInquire(AilSrcImage, M_SIZE_Y, M_NULL),
               MbufInquire(AilSrcImage, M_TYPE,   M_NULL),
               M_IMAGE+M_DISP, 
               &AilDisplayImage);

   MbufClear(AilDisplayImage, 0L);
   MbufCopy(AilSrcImage, AilDisplayImage);

   // Display the image buffer.
   MdispSelect(AilDisplay, AilDisplayImage);

   // Prepare for overlay annotations.
   AIL_ID AilOverlayImage;
   MdispControl(AilDisplay, M_OVERLAY, M_ENABLE);
   MdispInquire(AilDisplay, M_OVERLAY_ID, &AilOverlayImage);
   MdispControl(AilDisplay, M_OVERLAY_CLEAR, M_DEFAULT);

   // Allocate CODE objects.
   AIL_ID AilCodeContext;
   McodeAlloc(AilSystem, M_DEFAULT, M_DEFAULT, &AilCodeContext);
   McodeModel(AilCodeContext, M_ADD, CodeType, M_NULL, M_DEFAULT, M_NULL);

   // Prepare bar code results buffer.
   AIL_ID AilCodeResult;
   McodeAllocResult(AilSystem, M_DEFAULT, &AilCodeResult);
   AIL_INT Status = !M_STATUS_READ_OK;
   
   for(AIL_INT ii = 0; ii < 2 && (Status != M_STATUS_READ_OK); ii++)
      {
      // Read codes from image.
      McodeRead(AilCodeContext, AilSrcImage, AilCodeResult);

      // Get decoding status.
      McodeGetResult(AilCodeResult, M_GENERAL, M_GENERAL, M_STATUS+M_TYPE_AIL_INT, &Status);

      // Check if the verification operation was successful.
      if (Status == M_STATUS_READ_OK)
         {
         // Set the drawing colors.
         MgraControl(M_DEFAULT, M_COLOR, M_COLOR_GREEN); 
         MgraControl(M_DEFAULT, M_BACKCOLOR, M_COLOR_GRAY); 

         // Draw a box around the code.
         McodeDraw(M_DEFAULT, AilCodeResult, AilOverlayImage, M_DRAW_BOX, M_ALL, M_GENERAL, M_DEFAULT);

         // Get decoded string.
         AIL_INT ResultStringSize;
         McodeGetResult(AilCodeResult, 0, M_GENERAL, M_STRING + M_STRING_SIZE+M_TYPE_AIL_INT, &ResultStringSize);
         AIL_TEXT_CHAR* ResultString = new AIL_TEXT_CHAR[ResultStringSize]; // Array of characters read.
         McodeGetResult(AilCodeResult, 0, M_GENERAL, M_STRING, ResultString);

         // Replace non printable characters with space.
         for(AIL_INT n=0; n < (ResultStringSize-1); n++)
            {
            if ((ResultString[n] < AIL_TEXT('!')) || (ResultString[n] > AIL_TEXT('~')))
               ResultString[n] = AIL_TEXT(' ');
            }

         // Add prefix to the string.
         AIL_CONST_TEXT_PTR PrefixString = AIL_TEXT("Read string: ");
         AIL_INT OutputStringSize = ResultStringSize + MosStrlen(PrefixString);
         AIL_TEXT_CHAR* OutputString = new AIL_TEXT_CHAR[OutputStringSize]; // Array of characters to draw.
         MosSprintf(OutputString, OutputStringSize, AIL_TEXT("%s%s"), PrefixString, ResultString);
         
         // Get coordinates of the bottom-left corner of the code.
         double BottomLeftX, BottomLeftY;
         McodeGetResult(AilCodeResult, 0, M_GENERAL, M_BOTTOM_LEFT_X, &BottomLeftX);
         McodeGetResult(AilCodeResult, 0, M_GENERAL, M_BOTTOM_LEFT_Y, &BottomLeftY);

         // Draw decoded string.
         MgraText(M_DEFAULT, 
                  AilOverlayImage, 
                  BottomLeftX,  
                  BottomLeftY+20, 
                  OutputString);

         delete [] OutputString;
         delete [] ResultString;

         MosPrintf(AIL_TEXT("The decoding is successful and the string result ")
            AIL_TEXT("is displayed under the code.\n"));
         }
      else
         {
         MosPrintf(AIL_TEXT("The code read operation fails!\n\n"));
         if(ii == 0)
            {
            MosPrintf(AIL_TEXT("Press any key to read the datamatrix using the dot-spacing setting.\n\n"));
            MosGetch();

            McodeControl(AilCodeContext, M_DOT_SPACING_MIN, 5);
            McodeControl(AilCodeContext, M_DOT_SPACING_MAX, 7);
            }
         }
      }

   MosPrintf(AIL_TEXT("Press any key to end.\n\n"));
   MosGetch();

   // Free Display image.
   MbufFree(AilDisplayImage);

   // Free objects.
   McodeFree(AilCodeResult);
   McodeFree(AilCodeContext);
   }
