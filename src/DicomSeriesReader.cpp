#include "DicomSeriesReader.h"

#include <dcmtk/dcmdata/dctk.h>
#include <dcmtk/dcmdata/dcdeftag.h>

#include <QDir>
#include <QdirIterator>
#include <qfile.h>
#include <QFileInfo>
#include <QDebug>

#include <map>
#include <algorithm>

#include <array>

#include "DicomImageView.h"

#include <cmath>

std::array<double, 3> CrossProduct(const std::array<double, 3>& a, const std::array<double, 3>& b)
{
	return {
		a[1] * b[2] - a[2] * b[1],
		a[2] * b[0] - a[0] * b[2],
		a[0] * b[1] - a[1] * b[0]
	};
}



bool DicomSeriesReader::ScanDirectory(const QString& directoryPath, std::vector<DicomStudy>& studies, QString& errorMessage)
{
	studies.clear();
	errorMessage.clear();

	QDir directory(directoryPath);

	if (!directory.exists())
	{
		errorMessage = "Directory does not exists: " + directoryPath;

		return false;
	}

	// find all files recursively
	QDirIterator iterator(directoryPath, QDir::Files, QDirIterator::Subdirectories);

	std::map<QString, size_t> studyIndexMap;

	while (iterator.hasNext())
	{
		QString filePath = iterator.next();

		QByteArray encodedPath = QFile::encodeName(filePath);

		DcmFileFormat fileFormat;

		OFCondition status = fileFormat.loadFile(encodedPath.constData());

		// skip files that are not valid DICOM files
		if (status.bad())
			continue;

		DcmDataset* dataset = fileFormat.getDataset();

		if (dataset == nullptr)
		{
			continue;
		}

		OFString studyUID;
		OFString seriesUID;


		//read study instance UID
		status = dataset->findAndGetOFString(DCM_StudyInstanceUID, studyUID);

		if (status.bad() || studyUID.empty())
		{
			continue;
		}

		//read series instance UID
		status = dataset->findAndGetOFString(DCM_SeriesInstanceUID, seriesUID);

		if (status.bad() || seriesUID.empty())
		{
			continue;
		}

		//convert OFString to QString
		QString studyInstanceUID = QString::fromLatin1(studyUID.c_str());

		QString seriesInstanceUId = QString::fromLatin1(seriesUID.c_str());

		//find or create the study
		size_t studyIndex;

		std::map<QString, size_t>::iterator studyIterator = studyIndexMap.find(studyInstanceUID);

		if (studyIterator == studyIndexMap.end())
		{
			DicomStudy study;

			study.studyInstanceUID = studyInstanceUID;

			OFString studyDate;
			dataset->findAndGetOFString(DCM_StudyDate, studyDate);
			study.studyDate = QString::fromLatin1(studyDate.c_str());

			OFString studyTime;
			dataset->findAndGetOFString(DCM_StudyTime, studyTime);

			OFCondition dateStatus = dataset->findAndGetOFString(DCM_StudyTime, studyTime);

			if (dateStatus.good())
			{
				study.studyDate = QString::fromLatin1(studyTime.c_str());
			}
			else
			{
				study.studyDate = "Unknown";
			}

			OFString studyDescription;
			dataset->findAndGetOFString(DCM_StudyDescription, studyDescription);
			study.studyDescription = QString::fromLatin1(studyDescription.c_str());

			OFCondition descriptionStatus = dataset->findAndGetOFString(DCM_StudyTime, studyTime);

			if (descriptionStatus.good())
			{
				study.studyDescription = QString::fromLatin1(studyDescription.c_str());
			}
			else
			{
				study.studyDescription = "Unknown";
			}

			OFString accessionNumber;
			dataset->findAndGetOFString(DCM_AccessionNumber, accessionNumber);
			study.accessionNumber = QString::fromLatin1(accessionNumber.c_str());

			OFString patientID;
			dataset->findAndGetOFString(DCM_PatientID, patientID);
			study.patientID = QString::fromLatin1(patientID.c_str());

			studyIndex = studies.size();

			studies.push_back(std::move(study));

			studyIndexMap[studyInstanceUID] = studyIndex;
		}
		else
		{
			studyIndex = studyIterator->second;
		}

		DicomStudy& currentStudy = studies[studyIndex];

		// find or create the series
		std::vector<DicomSeries>::iterator seriesIterator = std::find_if(currentStudy.series.begin(), currentStudy.series.end(), [&](const DicomSeries& series)
			{
				return series.seriesInstanceUID == seriesInstanceUId;
			}
		);

		if (seriesIterator == currentStudy.series.end())
		{
			DicomSeries series;

			series.studyInstanceUID = studyInstanceUID;
			series.seriesInstanceUID = seriesInstanceUId;

			OFString modality;
			dataset->findAndGetOFString(DCM_Modality, modality);
			series.modality = QString::fromLatin1(modality.c_str());

			OFString seriesNumber;
			dataset->findAndGetOFString(DCM_SeriesNumber, seriesNumber);
			series.seriesNumber = QString::fromLatin1(seriesNumber.c_str());

			OFString seriesDescription;
			dataset->findAndGetOFString(DCM_SeriesDescription, seriesDescription);
			series.seriesDescription = QString::fromLatin1(seriesDescription.c_str());

			OFString bodyPart;
			dataset->findAndGetOFString(DCM_BodyPartExamined, bodyPart);
			series.bodyPartExamined = QString::fromLatin1(bodyPart.c_str());

			OFString protocolName;
			dataset->findAndGetOFString(DCM_ProtocolName, protocolName);
			series.protocolName = QString::fromLatin1(protocolName.c_str());

			series.numberOfImages = 1;

			currentStudy.series.push_back(std::move(series));

			seriesIterator = currentStudy.series.end() - 1;
		}

		seriesIterator->imageFilePaths.push_back(filePath);

		// create image information
		DicomImageInfo imageInfo;

		imageInfo.filePath = filePath;

		// read image position (Patient) (0020, 0032)
		OFString imagePosition;

		OFCondition positionStatus = dataset->findAndGetOFStringArray(DCM_ImagePositionPatient, imagePosition);

		if (positionStatus.good())
		{
			QStringList positionValues = QString::fromLatin1(imagePosition.c_str()).split('\\');

			if (positionValues.size() == 3)
			{
				for (int i = 0; i < 3; ++i)
				{
					bool valid = true;
					for (int i = 0; i < 3; ++i)
					{
						bool ok = false;

						double value = positionValues[i].trimmed().toDouble(&ok);

						if (!ok) {
							valid = false;
							break;
						}

						imageInfo.imagePosition[i] = value;	
					}

					imageInfo.hasImagePosition = valid;
				}
			}
		}

		//read image orientation (Patient) (0020, 0037)
		OFString imageOrientation;
		OFCondition orientationStatus = dataset->findAndGetOFStringArray(DCM_ImageOrientationPatient, imageOrientation);

		if (orientationStatus.good())
		{
			QStringList orientationValues = QString::fromLatin1(imageOrientation.c_str()).split('\\');

			if (orientationValues.size() == 6)
			{
				bool valid = true;

				for (int i = 0; i < 6; ++i)
				{
					bool ok = false;
					double value = orientationValues[i].trimmed().toDouble(&ok);

					if (!ok)
					{
						valid = false;
						break;
					}

					imageInfo.imageOrientation[i] = value;
				}
				imageInfo.hasImageOrientation = valid;
			}
		}

		// read instance number (0020, 0013)
		Sint32 instanceNumber = 0;

		OFCondition instanceStatus = dataset->findAndGetSint32(DCM_InstanceNumber, instanceNumber);

		if (instanceStatus.good())
		{
			imageInfo.instanceNumber = static_cast<int>(instanceNumber);
		}

		// store image information 
		seriesIterator->images.push_back(std::move(imageInfo));
		seriesIterator->numberOfImages = static_cast<unsigned int>(seriesIterator->images.size());
	}

	for (DicomStudy& study : studies)
	{
		for (DicomSeries& series : study.series)
		{
			series.hasMissingGeometry = false;

			if (series.images.empty())
			{
				continue;
			}

			const DicomImageInfo& firstImage = series.images.front();

			if (!firstImage.hasImagePosition || !firstImage.hasImageOrientation)	
			{
				series.hasMissingGeometry = true;

				qDebug() << "First image missing geometry information: " << firstImage.filePath;
				continue;
			}

			std::array<double, 3> firstDirection = {
				firstImage.imageOrientation[0],
				firstImage.imageOrientation[1],
				firstImage.imageOrientation[2]
			};

			std::array<double, 3> secondDirection = {
				firstImage.imageOrientation[3],
				firstImage.imageOrientation[4],
				firstImage.imageOrientation[5]
			};

			for (const DicomImageInfo& image : series.images)
			{
				if (!image.hasImageOrientation)
				{
					continue;
				}

				for (int i = 0; i < 6; ++i)
				{
					if (std::abs(image.imageOrientation[i] - firstImage.imageOrientation[i]) > 1e-3)
					{
						series.hasConsistentOrientation = false;

						qDebug() << "Inconsistent image orientation for series: " << series.seriesNumber << "Image:" << image.filePath << "Orientation component"  << i;

						break;
					}
				}
			}

			double firstDirectionLength = std::sqrt(
				firstDirection[0] * firstDirection[0] +
				firstDirection[1] * firstDirection[1] +
				firstDirection[2] * firstDirection[2]
			);

			double secondDirectionLength = std::sqrt(
				secondDirection[0] * secondDirection[0] +
				secondDirection[1] * secondDirection[1] +
				secondDirection[2] * secondDirection[2]
			);

			if (firstDirectionLength < 1e-8 || secondDirectionLength < 1e-8)
			{
				series.hasMissingGeometry = true;
				series.hasConsistentOrientation = false;

				qDebug() << "Invalid image orientation vectors for series: " << series.seriesNumber;

				continue;
			}

			double orientationDotProduct = std::sqrt(
				firstDirection[0] * firstDirection[0] +
				firstDirection[1] * firstDirection[1] +
				firstDirection[2] * firstDirection[2] 

			);

			if(std::abs(orientationDotProduct) < 1e-3)
			{
				series.hasMissingGeometry = true;

				qDebug() << "Invalid orientation dot product for series: " << series.seriesNumber << "Dot product:" << orientationDotProduct;

				continue;
			}

			std::array<double, 3> sliceNormal = CrossProduct(firstDirection, secondDirection);



			double normalLength = std::sqrt(
				sliceNormal[0] * sliceNormal[0] +
				sliceNormal[1] * sliceNormal[1] +
				sliceNormal[2] * sliceNormal[2]
			);

			if (normalLength < 1e-8)
			{
				continue;
			}

			for (DicomImageInfo& image : series.images)
			{
				if (!image.hasImagePosition || !image.hasImageOrientation)
				{
					series.hasMissingGeometry = true;

					qDebug() << "Image missing geometry information: " << image.filePath << "Position available:" << image.hasImagePosition << "Orientation available:" << image.hasImageOrientation;

					continue;
				}

				image.slicePosition =
					image.imagePosition[0] * sliceNormal[0] +
					image.imagePosition[1] * sliceNormal[1] +
					image.imagePosition[2] * sliceNormal[2];
			}

			qDebug() << "Series" << series.seriesNumber
				<< "Images:" << series.images.size();

			for (const DicomImageInfo& image : series.images)
			{
				qDebug() << "Instance:" << image.instanceNumber
					<< "Slice Position:" << image.slicePosition;
			}

			// Sort images by anatomical slice position

			std::sort(
				series.images.begin(),
				series.images.end(),
				[](const DicomImageInfo& a, const DicomImageInfo& b)
				{
					return a.slicePosition < b.slicePosition;
				}
			);

			//rebuild file paths in the same order
			series.imageFilePaths.clear();

			for (const DicomImageInfo& image : series.images)
			{
				series.imageFilePaths.push_back(image.filePath);
			}

			qDebug() << "\nSorted Series:" << series.seriesNumber;

			for (const DicomImageInfo& image : series.images)
			{
				qDebug() << "Instance:" << image.instanceNumber
					<< "Slice position:" << image.slicePosition;
			}

			qDebug() << "\nSlice spacing" << series.seriesNumber;

			double totalSpacing = 0.0;
			double minimumSpacing = 0.0;
			double maximumSpacing = 0.0;
			bool firstSpacing = true;

			series.hasDuplicateSlices = false;

			for (size_t i = 1; i < series.images.size(); ++i)
			{
				double spacing = series.images[i].slicePosition - series.images[i - 1].slicePosition;

				if (firstSpacing)
				{
					minimumSpacing = spacing;
					maximumSpacing = spacing;
					firstSpacing = false;
				}
				else
				{
					if (spacing < minimumSpacing)
					{
						minimumSpacing = spacing;
					}
					if (spacing > maximumSpacing)
					{
						maximumSpacing = spacing;
					}
				}

				totalSpacing += spacing;

				if (std::abs(spacing) < 0.001)
				{
					series.hasDuplicateSlices = true;

					qDebug() << "Duplicate slice detected between instances"
						<< series.images[i - 1].instanceNumber
						<< "and"
						<< series.images[i].instanceNumber;
				}

				qDebug() << "Between instances"
					<< series.images[i - 1].instanceNumber
					<< "and"
					<< series.images[i].instanceNumber
					<< ":" << spacing << "mm";
			}

			if (!firstSpacing)
			{
				series.averageSliceSpacing = totalSpacing / (series.images.size() - 1);

				series.minimumSliceSpacing = minimumSpacing;
				series.maximumSliceSpacing = maximumSpacing;
			}

			series.hasConsistentSliceSpacing = true;

			for (size_t i = 1; i < series.images.size(); ++i)
			{
				double spacing = series.images[i].slicePosition - series.images[i - 1].slicePosition;

				double tolerance = series.averageSliceSpacing * 0.05; // 1% tolerance

				if (std::abs(spacing - series.averageSliceSpacing) > tolerance)
				{
					series.hasConsistentSliceSpacing = false;
					break;
				}
			}

			qDebug() << "series:" << series.seriesNumber
				<< "Average slice spacing:" << series.averageSliceSpacing << "mm"
				<< "Minimum slice spacing:" << series.minimumSliceSpacing << "mm"
				<< "Maximum slice spacing:" << series.maximumSliceSpacing << "mm";

			qDebug() << "Consistent slice spacing:" << series.hasConsistentSliceSpacing;
			qDebug() << "Duplicate slices detected:" << series.hasDuplicateSlices;
			qDebug() << "Missing geometry information:" << series.hasMissingGeometry;
			qDebug() << "Consistent orientation:" << series.hasConsistentOrientation;
		}
	}
	return true;
}; 