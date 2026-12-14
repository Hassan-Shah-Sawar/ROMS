#pragma once

#include <QImage>
#include <QImageReader>
#include <QString>
#include <QFileInfo>
#include <QDebug>

#ifdef Q_OS_WIN
#include <windows.h>
#include <gdiplus.h>
#endif

namespace ImageLoader {

    inline QImage loadAnyImage(const QString& filePath, QString* errorOut = nullptr) {
        if (filePath.trimmed().isEmpty() || !QFileInfo::exists(filePath)) {
            if (errorOut) *errorOut = "Image file does not exist.";
            return QImage();
        }

        // Stage 1: Qt QImageReader (direct read without canRead() false-negatives)
        {
            QImageReader reader(filePath);
            reader.setAutoTransform(true);
            reader.setDecideFormatFromContent(true);
            QImage img = reader.read();
            if (!img.isNull()) {
                return img;
            }
            if (errorOut) {
                *errorOut = reader.errorString();
            }
        }

        // Stage 2: Native Windows GDI+ Fallback
#ifdef Q_OS_WIN
        Gdiplus::GdiplusStartupInput gdiplusStartupInput;
        ULONG_PTR gdiplusToken = 0;
        if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) == Gdiplus::Ok) {
            QImage result;
            {
                const std::wstring wPath = filePath.toStdWString();
                Gdiplus::Bitmap bmp(wPath.c_str());
                if (bmp.GetLastStatus() == Gdiplus::Ok && bmp.GetWidth() > 0 && bmp.GetHeight() > 0) {
                    const int w = static_cast<int>(bmp.GetWidth());
                    const int h = static_cast<int>(bmp.GetHeight());
                    result = QImage(w, h, QImage::Format_ARGB32);

                    Gdiplus::Rect rect(0, 0, w, h);
                    Gdiplus::BitmapData bmpData;
                    if (bmp.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bmpData) == Gdiplus::Ok) {
                        for (int y = 0; y < h; ++y) {
                            const uchar* srcLine = static_cast<const uchar*>(bmpData.Scan0) + y * bmpData.Stride;
                            memcpy(result.scanLine(y), srcLine, static_cast<size_t>(w) * 4);
                        }
                        bmp.UnlockBits(&bmpData);
                    }
                }
            }
            Gdiplus::GdiplusShutdown(gdiplusToken);

            if (!result.isNull()) {
                if (errorOut) errorOut->clear();
                return result;
            }
        }
#endif

        qWarning() << "ImageLoader failed for:" << filePath
            << "| Qt formats:" << QImageReader::supportedImageFormats();
        return QImage();
    }

} // namespace ImageLoader