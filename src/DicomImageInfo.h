#pragma once

#include <QString>
#include <array>

struct DicomImageInfo
{
	QString filePath;
	bool hasImagePosition = false;
	bool hasImageOrientation = false;

	// Image orientation (Patient) - DICOM tag (0020,0032)
	std::array<double, 3> imagePosition{};

	// Image orientation (Patient) - DICOM tag (0020,0037)
	std::array<double, 6> imageOrientation{};

	// Instance number - DICOM tag (0020,0013)
	int instanceNumber = 0;

	//calculated anatomicam position along the slice direction (z-axis) in patient coordinate system
	double slicePosition = 0.0;
};
