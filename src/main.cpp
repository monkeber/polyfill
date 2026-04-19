#include <opencv2/core.hpp>
#include <opencv2/core/mat.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <unordered_map>
#include <utility>

//! Takes a 1D matrix of integer values, computes unique values, returning a map of such values and
//! pairs of (index of first occurrence, count of occurrence).
std::unordered_map<std::int32_t, std::pair<std::uint32_t, std::uint32_t>> unique(const cv::Mat& mat)
{
	std::unordered_map<std::int32_t, std::pair<std::uint32_t, std::uint32_t>> result;
	for (std::size_t i{ 0 }; i < mat.cols; ++i)
	{
		const auto value{ mat.at<std::int32_t>(0, i) };
		if (result.count(value) == 0)
		{
			result[value] = std::make_pair(i, 1);
		}
		else
		{
			result[value].second += 1;
		}
	}

	return result;
}

//! Takes image and labels matrices, transforms them into 1D arrays and sorts the pixels based on
//! labels order to group the pixels into segments and sort them according to the labels order.
std::pair<cv::Mat, cv::Mat> sortLabelsAndPixels(const cv::Mat& image, const cv::Mat& labels)
{
	cv::Mat labelsFlat{ labels.reshape(0, 1) };
	std::int32_t* labelsFlatPtr{ labelsFlat.ptr<std::int32_t>(0) };

	cv::Mat pixelsFlat{ image.reshape(0, 1) };
	cv::Vec3b* pixelsFlatPtr{ pixelsFlat.ptr<cv::Vec3b>(0) };

	cv::Mat sortedIndices;
	cv::sortIdx(labelsFlat, sortedIndices, cv::SORT_EVERY_ROW + cv::SORT_ASCENDING);
	std::int32_t* sortedIndicesPtr{ sortedIndices.ptr<std::int32_t>(0) };

	cv::Mat labelsSorted;
	labelsSorted.create(1, labelsFlat.cols, labelsFlat.type());

	cv::Mat pixelsSorted;
	pixelsSorted.create(1, pixelsFlat.cols, pixelsFlat.type());

	std::int32_t* labelsSortedPtr{ labelsSorted.ptr<std::int32_t>(0) };
	cv::Vec3b* pixelsSortedPtr{ pixelsSorted.ptr<cv::Vec3b>(0) };
	for (std::uint32_t i{ 0 }; i < sortedIndices.cols; ++i)
	{
		labelsSortedPtr[i] = labelsFlatPtr[sortedIndicesPtr[i]];
		pixelsSortedPtr[i] = pixelsFlatPtr[sortedIndicesPtr[i]];
	}

	return { pixelsSorted, labelsSorted };
}

//! Splits the sorted pixels into groups based on the order of labels. The input matrices should be
//! the same size and labels should be sorted.
std::vector<cv::Mat> splitIntoGroups(const cv::Mat& pixelsSorted, const cv::Mat& labelsSorted)
{
	const auto labelsData{ unique(labelsSorted) };

	std::vector<cv::Mat> pixelGroups{ labelsData.size() };
	for (std::size_t i{ 1 }; i < labelsData.size(); ++i)
	{
		pixelGroups[i - 1] = pixelsSorted(
			cv::Range::all(), cv::Range(labelsData.at(i - 1).first, labelsData.at(i).first));
	}
	pixelGroups[labelsData.size() - 1] = pixelsSorted(
		cv::Range::all(), cv::Range(labelsData.at(labelsData.size() - 1).first, pixelsSorted.cols));

	return pixelGroups;
}

//! Overrides pixel values in the image based on the lookup table.
void applyLUT(cv::Mat& image, const cv::Mat& labels, const cv::Mat& lookup)
{
	const std::int32_t channels{ image.channels() };

	std::int32_t nRows{ image.rows };
	std::int32_t nCols{ image.cols };

	if (image.isContinuous() && labels.isContinuous())
	{
		nCols *= nRows;
		nRows = 1;
	}

	cv::Vec3b* imPtr{ nullptr };
	const std::int32_t* labelPtr{ nullptr };
	const cv::Vec3b* lutData{ lookup.ptr<cv::Vec3b>() };
	for (std::int32_t i{ 0 }; i < nRows; ++i)
	{
		imPtr = image.ptr<cv::Vec3b>(i);
		labelPtr = labels.ptr<std::int32_t>(i);
		for (std::int32_t j{ 0 }; j < nCols; ++j)
		{
			imPtr[j] = lutData[labelPtr[j]];
		}
	}
}

//! Utility function for reading images.
cv::Mat readImage(const std::string& filepath, const int flags)
{
	cv::Mat image{ cv::imread(filepath, flags) };
	if (image.empty())
	{
		throw std::runtime_error{ "Cannor read the image: " + filepath };
	}

	return image;
}

//! Utility function for writing images into files.
void writeImage(const cv::Mat& image, const std::string& filename, const bool grayScale)
{
	if (!grayScale)
	{
		cv::Mat imageToSave;
		cv::cvtColor(image, imageToSave, cv::COLOR_RGB2BGR);
		cv::imwrite(filename, imageToSave);
	}
	else
	{
		cv::Mat normalized;
		cv::normalize(image, normalized, 0.0, 255.0, cv::NORM_MINMAX);
		normalized.convertTo(normalized, CV_8U);
		cv::imwrite(filename, normalized);
	}
}

//! Parses the arguments provided to the program. Returns a pair of (mask path, image path).
std::pair<std::string, std::string> readArgs(int argc, char* argv[])
{
	if (argc != 3)
	{
		throw std::invalid_argument{
			"Program expects two parameters: prog <mask path> <image path>"
		};
	}

	return { argv[1], argv[2] };
}

int main(int argc, char* argv[])
{
	const auto [maskPath, imagePath] = readArgs(argc, argv);
	cv::Mat mask{ readImage(maskPath, cv::IMREAD_GRAYSCALE) };
	// To properly divide segments, the lines in the mask might be smoothed, we need to avoid this.
	cv::threshold(mask, mask, 127, 255, cv::THRESH_BINARY);

	cv::Mat image{ readImage(imagePath, cv::IMREAD_COLOR_RGB) };

	cv::TickMeter timer;
	timer.start();

	cv::Mat labels;
	const auto labelsNum{ cv::connectedComponents(mask, labels, 8, CV_32S) };

	const auto [pixelsSorted, labelsSorted] = sortLabelsAndPixels(image, labels);

	std::vector<cv::Mat> pixelGroups{ splitIntoGroups(pixelsSorted, labelsSorted) };

	cv::Mat lookup;
	lookup.create(1, labelsNum, CV_8UC3);

	for (std::size_t i{ 0 }; i < pixelGroups.size(); ++i)
	{
		cv::Mat pixelsPacked;
		pixelsPacked.create(1, pixelGroups[i].cols, CV_32SC1);
		for (std::size_t p{ 0 }; p < pixelGroups[i].cols; ++p)
		{
			const auto pixel{ pixelGroups[i].at<cv::Vec3b>(0, p) };
			pixelsPacked.at<std::int32_t>(0, p) = static_cast<std::int32_t>(pixel[0]) << 16
				| static_cast<std::int32_t>(pixel[1]) << 8 | static_cast<std::int32_t>(pixel[2]);
		}

		const auto colors{ unique(pixelsPacked) };
		const auto iter{ std::max_element(
			colors.begin(), colors.end(), [](const auto& left, const auto& right) {
				// To mimic python's behaviour.
				if (left.second.second != right.second.second)
				{
					return left.second.second < right.second.second;
				}
				return left.first > right.first;
			}) };
		if (iter != colors.end())
		{
			const auto val{ iter->first };
			lookup.at<cv::Vec3b>(0, i) = cv::Vec3b{
				static_cast<uchar>(val >> 16 & 0xFF),
				static_cast<uchar>(val >> 8 & 0xFF),
				static_cast<uchar>(val & 0xFF),
			};
		}
	}

	applyLUT(image, labels, lookup);
	timer.stop();

	std::cout << "Processing took " << timer.getTimeSec() << " seconds" << std::endl;

	writeImage(image, "output.png", false);

	// cv::cvtColor(image, image, cv::COLOR_RGB2BGR);
	// cv::imshow("Image", image);
	// cv::waitKey();
}
