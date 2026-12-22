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

	std::vector<QString> imageFilePaths;
	std::vector<DicomImageInfo> images;
};
