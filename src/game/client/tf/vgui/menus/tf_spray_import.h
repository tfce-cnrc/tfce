// Purpose: Converts an image into a spray the game can use

#ifndef TF_SPRAY_IMPORT_H
#define TF_SPRAY_IMPORT_H
#ifdef _WIN32
#pragma once
#endif

// Converts a .png, .jpg or .tga file into materials/vgui/logos/<name>.vtf, with
// the decal material beside it and an unlit copy under logos/ui/ for menus. The
// image keeps its proportions, centered on a transparent square of at most 256.
// On success, pszNameOut holds the spray's name (the value of cl_logofile
// without directory or extension).
bool TFSpray_Import( const char *pszPath, char *pszNameOut, int nNameOutLen );

#endif // TF_SPRAY_IMPORT_H
