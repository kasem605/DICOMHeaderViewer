#pragma once

#include "DicomStudy.h"


class DicomSeriesReader
{
public:
	bool ScanDirectory(const QString& directoryPath, std::vector<DicomStudy>& studies, QString& errorMessage);
};
