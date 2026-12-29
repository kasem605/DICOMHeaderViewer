#pragma once

#include <QString>
#include <vector>
#include "DicomImageInfo.h"

class DicomSeries
{
	public:
	QString seriesInstanceUID;
	QString studyInstanceUID;

	QString modality;
	QString seriesNumber;
	QString seriesDescription;

	QString bodyPartExamined;
	QString protocolName;

	unsigned int numberOfImages = 0;

	double averageSliceSpacing = 0.0;
	double minimumSliceSpacing = 0.0;
	double maximumSliceSpacing = 0.0;

	bool hasConsistentSliceSpacing = true;

	bool hasDuplicateSlices = false;

	bool hasMissingGeometry = false;

	bool hasConsistentOrientation = true;

	std::vector<QString> imageFilePaths;
	std::vector<DicomImageInfo> images;
};
