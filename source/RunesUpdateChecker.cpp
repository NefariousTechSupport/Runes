/*
	File:
		RunesUpdateChecker.cpp

	Description:
		Checks github releases if a next update is out.
*/
#include "RunesUpdateChecker.hpp"

#include "RunesDebug.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>

static void ParseVersion(const QString& version, uint32_t* major, uint32_t* minor, uint32_t* hotfix)
{
	QString versionCopy = version;

	if (versionCopy.startsWith("v"))
	{
		versionCopy = versionCopy.removeFirst();
	}

	QStringList parts = versionCopy.split(".");
	if (parts.size() > 0)
	{
		*major = parts[0].toInt();
	}
	if (parts.size() > 1)
	{
		*minor = parts[1].toInt();
	}
	if (parts.size() > 2)
	{
		*hotfix = parts[2].toInt();
	}
}

void Runes::UpdateChecker::checkForUpdate(const QObject* context, std::function<void(const QString&)> newReleaseCallback)
{
	// I know i'm leaking memory here, let's just not worry about it
	static QNetworkAccessManager* manager = new QNetworkAccessManager();

	QObject::connect(manager, &QNetworkAccessManager::finished, context, [=](QNetworkReply* reply)
	{
		if (reply->error())
		{
			static_assert(sizeof(wchar_t) == sizeof(ushort));
			RUNES_LOG_WARN("failed to grab update information because {}", std::wstring_view(reinterpret_cast<const wchar_t*>(reply->errorString().utf16())));
			return;
		}

		QJsonParseError error;
		QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &error);
		if (error.error != QJsonParseError::NoError)
		{
			static_assert(sizeof(wchar_t) == sizeof(ushort));
			RUNES_LOG_FATAL("Failed to parse releases json because {}", std::wstring_view(reinterpret_cast<const wchar_t*>(error.errorString().utf16())));
			return;
		}

		RUNES_LOG_INFO("Parsed release json");
		if (!doc.isArray())
		{
			return;
		}

		uint32_t curMajor = 0;
		uint32_t curMinor = 0;
		uint32_t curHotfix = 0;
		ParseVersion(RUNES_RELEASE_TAG, &curMajor, &curMinor, &curHotfix);

		bool shouldUpdate = false;

		const QJsonArray& root = doc.array();
		for (qsizetype r = 0; r < root.size(); r++)
		{
			const QJsonValue& release = root[r];
			if (!release.isObject())
			{
				continue;
			}

			const QJsonObject& releaseObj = release.toObject();
			if (!releaseObj.contains("tag_name"))
			{
				continue;
			}
			QString releaseTag = releaseObj["tag_name"].toString();
			uint32_t major = 0;
			uint32_t minor = 0;
			uint32_t hotfix = 0;
			ParseVersion(releaseTag, &major, &minor, &hotfix);

			if (releaseTag != RUNES_RELEASE_TAG)
			{
				bool isHigherThanCurrent = false;
				if (major > curMajor)
				{
					isHigherThanCurrent = true;
				}
				if (major == curMajor && minor > curMinor)
				{
					isHigherThanCurrent = true;
				}
				if (major == curMajor && minor == curMinor && hotfix > curHotfix)
				{
					isHigherThanCurrent = true;
				}

				if (isHigherThanCurrent)
				{
					shouldUpdate = true;
					curMajor  = major;
					curMinor  = minor;
					curHotfix = hotfix;
				}
			}
		}

		if (shouldUpdate)
		{
			newReleaseCallback(QString("v%1.%2.%3").arg(curMajor).arg(curMinor).arg(curHotfix));
		}
	});

	QNetworkRequest networkRequest(QUrl("https://api.github.com/repos/" RUNES_GITHUB_OWNER "/" RUNES_GITHUB_REPO "/releases"));
	manager->get(networkRequest);
}
