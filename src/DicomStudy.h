#pragma once

#include <vector>
#include <QString>

#include "DicomSeries.h"

class DicomStudy
{
public:
	QString studyInstanceUID;
	QString studyDate;
	QString studyTime;
	QString studyDescription;
	QString accessionNumber;
	QString patientID;

	std::vector<DicomSeries> series;
};
