#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <opencv2/core.hpp>
#include <opencv2/core/mat.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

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

void applyLUT(cv::Mat& image, const cv::Mat& labels, const cv::Mat& lookup)
{
	int channels = image.channels();

	int nRows = image.rows;
	int nCols = image.cols;

	if (image.isContinuous() && labels.isContinuous())
	{
		nCols *= nRows;
		nRows = 1;
	}

	int i{ 0 }, j{ 0 };
	cv::Vec3b* im{ nullptr };
	const std::int32_t* label{ nullptr };
	const cv::Vec3b* lutData{ lookup.ptr<cv::Vec3b>() };
	for (i = 0; i < nRows; ++i)
	{
		im = image.ptr<cv::Vec3b>(i);
		label = labels.ptr<std::int32_t>(i);
		for (j = 0; j < nCols; ++j)
		{
			labels.at<std::uint32_t>();
			im[j] = lutData[label[j]];
		}
	}
}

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

int main()
{
	// cv::Mat mask{ cv::imread("../../../images/mask.png", cv::IMREAD_GRAYSCALE)(
	// 	cv::Range(0, 100), cv::Range(0, 100))
	// 		.clone() };
	// cv::threshold(mask, mask, 127, 255, cv::THRESH_BINARY);

	// cv::Mat image{ cv::imread("../../../images/color_mask.png", cv::IMREAD_COLOR_RGB)(
	// 	cv::Range(0, 100), cv::Range(0, 100))
	// 		.clone() };
	cv::Mat mask{ cv::imread("../../../images/mask.png", cv::IMREAD_GRAYSCALE) };
	cv::threshold(mask, mask, 127, 255, cv::THRESH_BINARY);

	cv::Mat image{ cv::imread("../../../images/pagani.jpg", cv::IMREAD_COLOR_RGB) };

	cv::Mat labels;
	const auto labelsNum{ cv::connectedComponents(mask, labels, 8, CV_32S) };

	auto [pixelsSorted, labelsSorted] = sortLabelsAndPixels(image, labels);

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
			pixelsPacked.at<std::int32_t>(0, p) = pixel[0] << 16 | pixel[1] << 8 | pixel[2];
		}

		const auto colors{ unique(pixelsPacked) };
		const auto iter{ std::max_element(
			colors.begin(), colors.end(), [](const auto& left, const auto& right) {
				return left < right;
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

	writeImage(image, "output.png", false);

	// cv::cvtColor(image, image, cv::COLOR_RGB2BGR);
	// cv::imshow("Image", image);
	// cv::waitKey();
}
