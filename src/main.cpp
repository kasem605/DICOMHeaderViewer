#include <QCoreApplication>
#include <QDebug>

#include "DicomSeriesReader.h"

int main(int argc, char* argv[])
{
	QCoreApplication app(argc, argv);

	DicomSeriesReader reader;

	std::vector<DicomStudy> studies;

	QString errorMessage;

	QString directoryPath = "D:/RSNA knee abnormality detection 2026/test_series/1.2.826.0.1.3680043.8.498.10062861783145312629332250977456991776/1.2.826.0.1.3680043.8.498.10543708582570884867685900269888836671";

	qDebug() << "Starting DICOM directory scan ...";
	qDebug() << "Directory:" << directoryPath;

	bool success = reader.ScanDirectory(directoryPath, studies, errorMessage);

	if (!success)
	{
		qDebug() << "Scan Failed!" << errorMessage;
		return 1;
	}

	qDebug() << "\nDICOM SCAN COMPLETED";
	qDebug() << "Number of studies" << studies.size();

	for (const DicomStudy& study : studies)
	{
		qDebug() << "\n------------------------------------------------------";
		qDebug() << "Study UID:" << study.studyInstanceUID;
		qDebug() << "Study Date:" << study.studyDate;
		qDebug() << "Study Description:" << study.studyDescription;
		qDebug() << "Patient ID:" << study.patientID;
		qDebug() << "Number of series:" << study.series.size();

		for (const DicomSeries& series : study.series)
		{
			qDebug() << "\n   Series UID:" << series.seriesInstanceUID;
			qDebug() << "   Modality:" << series.modality;
			qDebug() << "   Series Number:" << series.seriesNumber;
			qDebug() << "   Description:" << series.seriesDescription;
			qDebug() << "   Images:" << series.numberOfImages;
			qDebug() << "   File paths:" << series.imageFilePaths.size();
			qDebug() << "   Image Metadata:" << series.images.size();

			if (!series.images.empty())
			{
				for (std::size_t i = 0; i < series.images.size(); ++i)
				{
					const DicomImageInfo& image = series.images[i];
					qDebug() << "   Image" << i + 1 << ":";
					qDebug() << "     File:" << image.filePath;
					qDebug() << "     Position:"
						<< image.imagePosition[0]
						<< image.imagePosition[1]
						<< image.imagePosition[2];
					qDebug() << "     Orientation";
					for (int j = 0; j < 6; ++j)
					{
						qDebug() << "       " << image.imageOrientation[j];
					}
					qDebug() << "     Instance number:"
						<< image.instanceNumber;
				}
			}

			int validPositionCount = 0;
			int validOrientationCount = 0;

			for (const DicomImageInfo& image : series.images)
			{
				if (image.hasImagePosition)
				{
					validPositionCount++;
				}

				if (image.hasImageOrientation)
				{
					validOrientationCount++;
				}
			}

			qDebug() << "Series:" << series.seriesNumber;

			qDebug() <<  "Valid positions"
					 << validPositionCount
				     << "/" << series.images.size();	

			qDebug() << "Valid Orientations:"
					 << validOrientationCount
					 << "/" << series.images.size();
		}
	}

	return 0;
}