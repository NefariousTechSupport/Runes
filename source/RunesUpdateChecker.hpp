/*
	File:
		RunesUpdateChecker.hpp

	Description:
		Checks github releases if a next update is out.
*/

#ifndef RUNES_UPDATE_CHECKER_H
#define RUNES_UPDATE_CHECKER_H

#include <QString>

#include <functional>

#define RUNES_GITHUB_OWNER "NefariousTechSupport"
#define RUNES_GITHUB_REPO  "Runes"

namespace Runes
{
	class UpdateChecker
	{
	public:
		static void checkForUpdate(const QObject* context, std::function<void(const QString&)> newReleaseCallback);

	private:
		UpdateChecker() = delete;
	};
};

#endif // RUNES_UPDATE_CHECKER_H
