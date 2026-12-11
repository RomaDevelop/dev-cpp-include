//------------------------------------------------------------------------------------------------------------------------------------------
#ifndef MQFILEDIR_H
#define MQFILEDIR_H
//------------------------------------------------------------------------------------------------------------------------------------------
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QFileInfo>
#include <QDateTime>
#include <QTextCodec>
#include <QMessageBox>
#include <QDirIterator>

#include "MyQShortings.h"
//------------------------------------------------------------------------------------------------------------------------------------------
struct MyQFileDir
{
	/// Возвращает пустую строку при успешном переименовании или текст ошибки
	inline static QString Rename(QString oldFile, QString newFile, bool forceCaseSensitiveRename);
		// если имена различнаются только в регистре QFile::rename не переименовывает (верно для ntfs)

	inline static QString GetCurrentFileNameFromRenameError(QString errorStr);

	inline static QFileInfo FindNewest(const QFileInfoList &files);
	inline static bool SetModifiedNow(const QString &filePath);

	inline static void BackupText(const QString &text, const QString &path, const QString &fileprefix = "", int maxbackupsCount = 100);

	enum RemoveWay {
		byNativeOrder,		// Native order file system
		byName,				// By name (1, 2, 3, A, B, C...)
		byModified,			// The most recently modified (oldest first)
		byRead,				// The most recently read (oldest first)
		smartModified,		// Maintains a remainCount of which 50% are today's, 20% are yesterday's, 10% are weekly, etc.
		smartRead			// Same, but sort by last read. For details see std::vector<FilesGroup> groups
	};
	inline static QString RemoveFiles(QString directory, int remainCount, RemoveWay removeWay);

	///\brief removes in all subcategories
	enum SortFlags { noSort, name, modified, read };
	inline static void RemoveOldFilesByDaysThreshold(const QString &directory, int daysThresholdToRemove, bool removeEmptySubcats,
									   SortFlags daysThresholdType = modified);

	inline static void RemoveEmptySubcats(const QString &directory);

	inline static bool RemoveDirIfEmpty(const QString &dirStr, bool ShowErrorMessage);

	inline static void ReplaceFileWithBackup(const QFileInfo &src, const QFileInfo &dst, const QString &backupPath);
	inline static void ReplaceFilesWithBackup(const QFileInfoList &filesToReplace, const QFileInfo &fileSrc, const QString &backupPath);

	inline static QStringList GetAllNestedDirs(QString path,
											   QDir::Filters filters = QDir::Dirs | QDir::NoDotAndDotDot,
											   QDir::SortFlag sort = QDir::NoSort);
	inline static QFileInfoList GetAllFiles(QString path, bool includeSubcats, const QStringList &extFilter = {});
    //inline static QFileInfoList GetAllFilesIncludeSubcats(QString path, const QStringList &extFilter = {})
    // { return GetAllFiles(std::move(path), extFilter, true); }

	inline static QStringList FileInfoListToStrList(const QFileInfoList &fileInfoList);
	inline static QFileInfoList StrListToFileInfoList(const QStringList &fileInfoList);

	using cbProgress_t = std::function<void(int copied)>;
	/// перезаписывает не спрашивая
	inline static bool CopyDirectory(QString directory, QString pathDestination, QString newName = "", cbProgress_t progress = nullptr);

	struct ReadResult { bool success = 0; QString content; };

	inline static bool			WriteFile(const QString &fileName, const QString &content, const char * encoding = "UTF-8");
	inline static bool			AppendFile(const QString &fileName, const QString &content, const char * encoding = "UTF-8");
	inline static QString		ReadFile1(const QString &fileName, const char * encoding = "UTF-8", bool *success = nullptr);
	inline static ReadResult	ReadFile2(const QString &fileName, const char * encoding = "UTF-8");

	inline static bool CopyFileWithReplace(const QString &file, const QString & fileDst);

	///\brief returns true if can't read or interval [readed_date-now] is bigger than daysInterval
	inline static std::pair<bool, QString> FileDateStampCheck(QString file, int daysInterval);
	inline static bool FileDateStampWriteCurrentDate(QString file);

private:
	inline static const std::string_view renameErrMarker = "currentFileName:";
};
//------------------------------------------------------------------------------------------------------------------------------------------

QString MyQFileDir::Rename(QString oldFile, QString newFile, bool forceCaseSensitiveRename)
{
#ifdef _WIN32
	if(newFile.size() and newFile[0] == ':')
		return "MyQFileDir::Rename detected char ':' in new file name ("+newFile+")\n\n"+renameErrMarker.data()+oldFile;
	for(int i=2; i<newFile.size(); i++)
		if(newFile[i] == ':')
			return QString("MyQFileDir::Rename detected char ':' in new file name ("+newFile+")\n\n")+renameErrMarker.data()+oldFile;
	/// terrible behavior: if char : contains in newFile QFile::rename corrupts file and returns true
	/// because of ADS — Alternate Data Streams
#else
DO_ONCE(qdbg << "MyQFileDir::Rename worked incorrect with ':' in new file on Windows, but not tested for current OS");
#endif

	if(forceCaseSensitiveRename)
	{
		oldFile = QDir::toNativeSeparators(oldFile);
		newFile = QDir::toNativeSeparators(newFile);
		if(oldFile.toLower() == newFile.toLower())
		{
			QFileInfo fi(oldFile);
			QString tmpNewFile;
			if(fi.fileName().size() < 4) tmpNewFile = newFile.chopped(1); // удаление 1 символа в конце для вставки цифры в цикле
			else /* имя файла >= 4 */ tmpNewFile = newFile.chopped(4) + "tmp"; // удаление 3+1 символов для вставки tmp и цифры в цикле
			
			for(int i=0; i<10; i++)
				if(!QFileInfo::exists(tmpNewFile + QChar('0'+i)))
				{
					tmpNewFile += QChar('0'+i);
					break;
				}
			if(tmpNewFile.size() != newFile.size())
				return "Can't create tmp name to forceCaseSensitiveRename\n\n" + oldFile + "\n\nto\n\n" + newFile
				        + "\n\n"+renameErrMarker.data()+oldFile;

			if(!QFile::rename(oldFile, tmpNewFile))
				return "QFile::rename returned false for forceCaseSensitiveRename(step1)\n\n" + oldFile + "\n\nto\n\n"
				        + tmpNewFile + "\n\n"+renameErrMarker.data()+oldFile;
			if(!QFile::rename(tmpNewFile, newFile))
				return "QFile::rename returned false for forceCaseSensitiveRename(step2)\n\n"
				        + tmpNewFile + "\n\nto\n\n" + newFile + "\n\n"+renameErrMarker.data()+tmpNewFile;
			return "";
		}
		else
		{
			if(QFile::rename(oldFile, newFile)) return "";
			else return "QFile::rename returned false for rename\n\n" + oldFile + "\n\nto\n\n" + newFile
			        + "\n\n"+renameErrMarker.data()+oldFile;
		}
	}
	if(QFile::rename(oldFile, newFile)) return "";
	else return "QFile::rename returned false for rename\n\n" + oldFile + "\n\nto\n\n" + newFile
	        + "\n\n"+renameErrMarker.data()+oldFile;
}

QString MyQFileDir::GetCurrentFileNameFromRenameError(QString errorStr)
{
	return errorStr.remove(0,errorStr.indexOf(renameErrMarker.data()) + renameErrMarker.size());
}

QFileInfo MyQFileDir::FindNewest(const QFileInfoList & files)
{
	QFileInfo newestModifFI;
	if(files.size())
	{
		newestModifFI = files[0];
		for(auto &f:files)
			if(f.lastModified() > newestModifFI.lastModified())
				newestModifFI = f;
	}
	return newestModifFI;
}

bool MyQFileDir::SetModifiedNow(const QString & filePath)
{
	QFile file(filePath);

	if (!file.open(QIODevice::ReadWrite)) {
		qCritical() << "Не удалось открыть файл "+filePath+":" << file.errorString();
		return false;
	}

	bool success = file.setFileTime(QDateTime::currentDateTime(), QFileDevice::FileModificationTime);

	file.close();

	return success;
}

void MyQFileDir::BackupText(const QString & text, const QString & path, const QString & fileprefix, int maxbackupsCount)
{
	if(!QDir().mkpath(path)) { QMbError("Error make path "+path); return; }
	QString curDtStr = QDateTime::currentDateTime().toString(DateTimeFormatForFileName);
	QString backupFile = path+"/"+fileprefix+curDtStr+".txt";
	bool writeRes = MyQFileDir::WriteFile(backupFile, text);
	if(!writeRes) { QMbError("Error write file "+backupFile); return; }

	MyQFileDir::RemoveFiles(path, maxbackupsCount, MyQFileDir::byNativeOrder);
}

QString MyQFileDir::RemoveFiles(QString directory, int remainCount, RemoveWay removeWay)
{
	QString ret;
	QDir dir(directory);
	if(!dir.exists())
	{
		ret += "directory ["+directory+"] not exists";
	}

	QFileInfoList files = dir.entryInfoList(QDir::Files);
	for(int i=static_cast<int>(files.size())-1; i>=0; i--)
		if(!files[i].isFile()) files.removeAt(i);

	if(files.size() < remainCount) return "";

	// All sorts descending, from new to old, to remove from the end
	static auto cmpName = [](const QFileInfo &a, const QFileInfo &b){
		return a.fileName() > b.fileName(); // sort by name (descending, i.e. Z Y X 5 4 3)
	};
	static auto cmpModified = [](const QFileInfo &a, const QFileInfo &b){
		return a.lastModified() > b.lastModified(); // sort by date modified (descending, i.e. 31 30 29)
	};
	static auto cmpRead = [](const QFileInfo &a, const QFileInfo &b){
		return a.lastRead() > b.lastRead(); // sort by date read (descending, i.e. 31 30 29)
	};
	/// Remove secondary compare by name in modified and read comparators,
	/// because no matter what old file will be removed if they date is same
	/// 29.05.2026

	if(removeWay == RemoveWay::byName)
		std::sort(files.begin(),files.end(),cmpName);
	else if(removeWay == RemoveWay::byModified)
		std::sort(files.begin(),files.end(),cmpModified);
	else if(removeWay == RemoveWay::byRead)
		std::sort(files.begin(),files.end(),cmpRead);
	else if(removeWay == RemoveWay::byNativeOrder) {}
	else if(removeWay == RemoveWay::smartModified or removeWay == RemoveWay::smartRead)
	{
		if(removeWay == RemoveWay::smartModified) std::sort(files.begin(), files.end(), cmpModified);
		else std::sort(files.begin(), files.end(), cmpRead);

		struct FilesGroup {
			int64_t maxDays;
			int64_t maxCount;
			FilesGroup(int64_t maxDaysTo, int64_t maxCount): maxDays{maxDaysTo}, maxCount{maxCount} {
				if(maxCount == 0) maxCount = 1;
			}
			QString Print()
			{
				return "maxDays="+QSn(maxDays)+" maxCount="+QSn(maxCount)
				        +" countBeforeRemove="+QSn(countBeforeRemove)+" countToRemove="+QSn(countToRemove);
			}

			int from = -1;
			int to = -1;
			int countBeforeRemove;
			int countToRemove;
			void CalcCount() {
				if (from == -1 || to == -1) {
					countBeforeRemove = 0;
					countToRemove = 0;
					return;
				}

				countBeforeRemove = to - from + 1;
				countToRemove = countBeforeRemove - maxCount;
				if(countToRemove < 0) countToRemove = 0;
			}
		};

		std::vector<FilesGroup> groups {
			{ 0,         int(remainCount * 0.5) },  // today
			{ 1,         int(remainCount * 0.2) },  // yesterday
			{ 7,         int(remainCount * 0.1) },  // week
			{ 30,        int(remainCount * 0.05) }, // month
			{ 61,        int(remainCount * 0.05) },
			{ 92,		 int(remainCount * 0.05) },
			{ 183,		 int(remainCount * 0.01) },
			{ 365,       int(remainCount * 0.01) },
			{ 365*2,     int(remainCount * 0.01) },
			{ 365*3,     int(remainCount * 0.01) },
			{ INT64_MAX, int(0) }
		};

		QDate now = QDate::currentDate();
		auto GetDate = removeWay == RemoveWay::smartModified ?
					  [](const QFileInfo &file){ return file.lastModified().date(); }
					: [](const QFileInfo &file){ return file.lastRead().date(); } ;

		size_t groupIdx = 0;
		for(int i=0; i<files.size(); i++)
		{
			const auto &file = files[i];
			qint64 days = GetDate(file).daysTo(now);
			if(days < 0) days = 0;

			// Move index to it's group
			while(days > groups[groupIdx].maxDays) {
				groupIdx++;
				if(groupIdx >= groups.size())
				{
					ret += "invalid patternIdx = "+QSn(groupIdx);
					return ret;
				}
			}

			auto &currentGroup = groups[groupIdx];
			if(currentGroup.from == -1) currentGroup.from = i;
			currentGroup.to = i;
		}

		// can add logic for transferring empty values ​​from one group to another

		for(auto &group:groups)
			group.CalcCount();

		qdbg << "----------------------------------------------------------------------------------";
		qdbg << "groups before removing";

		for(auto &group:groups)
		{
			if(group.countBeforeRemove > 0)
			{
				qdbg << "----------------------------------------------------------------------------------";
				qdbg << "group:" << group.Print();
				for (int i = group.from; i <= group.to; ++i)
				{
					qdbg << "file "+files[i].filePath()+" "+files[i].lastModified().toString(DateTimeFormat);
				}
			}
		}


		qdbg << "----------------------------------------------------------------------------------";
		qdbg << "removing start";

		for(auto &group:groups)
		{
			qdbg << "----------------------------------------------------------------------------------";
			qdbg << "group:" << group.Print();

			if (group.countToRemove <= 0)
			{
				qdbg << "nothing to remove";
				continue;
			}

			// If remove all
			if (group.countToRemove >= group.countBeforeRemove) {

				for (int i = group.from; i <= group.to; ++i)
				{
					qdbg << "removing "+files[i].filePath()+" "+files[i].lastModified().toString(DateTimeFormat);
					if(!QFile::remove(files[i].filePath()))
					{
						ret += "can't remove file [" + files[i].filePath() + "]\n";
					}
				}
				continue;
			}

			int countToRemain = group.countBeforeRemove - group.countToRemove;
			int accumulator = 0;

			//  Bresenham's line algorithm
			for (int i = group.from; i <= group.to; ++i) {
				accumulator += countToRemain;

				if (accumulator >= group.countBeforeRemove) {
					accumulator -= group.countBeforeRemove;
					continue; // file remains
				}

				// file removing
				qdbg << "removing "+files[i].filePath()+" "+files[i].lastModified().toString(DateTimeFormat);
				if(!QFile::remove(files[i].filePath()))
				{
					ret += "can't remove file [" + files[i].filePath() + "]\n";
				}
			}
		}

		return ret;
	}
	else ret += "unreleased sort flag ("+QString::number(removeWay)+")";

	// Remove last
	while (files.size() > remainCount) {
		if(!QFile(files.back().filePath()).remove())
			ret += "can't remove file ["+files.back().filePath()+"]\n";
		files.removeLast();
	}
	return ret;
}

void MyQFileDir::RemoveOldFilesByDaysThreshold(const QString &directory, int daysThresholdToRemove,
											   bool removeEmptySubcats, SortFlags daysThresholdType)
{
	QDir dir(directory);
	if (!dir.exists()) return;

	QDateTime currentDate = QDateTime::currentDateTime();

	QDirIterator it(directory, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
	while(it.hasNext())
	{
		it.next();
		QFileInfo fileInfo = it.fileInfo();
		QDateTime dateTimeOfFile = fileInfo.lastModified();

		if(daysThresholdType == modified) dateTimeOfFile = fileInfo.lastModified();
		else if(daysThresholdType == read) dateTimeOfFile = fileInfo.lastRead();
		else qdbg << "RemoveOldFiles2: error, wrong daysThresholdType " + QSn(daysThresholdType);

		qint64 daysDiffrence = dateTimeOfFile.daysTo(currentDate);

		if(daysDiffrence > daysThresholdToRemove)
		{
			QFile::remove(fileInfo.absoluteFilePath());
		}
	}

	if(removeEmptySubcats) RemoveEmptySubcats(directory);
}

void MyQFileDir::RemoveEmptySubcats(const QString &directory)
{
	QDir dir(directory);
	const QStringList subDirs = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
	for (const QString &subDir : subDirs)
	{
		RemoveEmptySubcats(dir.filePath(subDir));
	}

	if(dir.isEmpty())
		dir.rmdir(".");
}

inline bool MyQFileDir::RemoveDirIfEmpty(const QString &dirStr, bool ShowErrorMessage)
{
	if(QDir dir(dirStr); dir.isEmpty())
	{
		if(!dir.rmdir(dirStr))
		{
			if(ShowErrorMessage) QMbError("Err removing dir " + dirStr);
			return false;
		}
	}
	return true;
}

void MyQFileDir::ReplaceFileWithBackup(const QFileInfo & src, const QFileInfo & dst, const QString & backupPath)
{
	QFile fileToReplace(dst.filePath());
	QString dateFormat = "yyyy.MM.dd hh:mm:ss:zzz";
	QString backupFile = backupPath + "/" + QDateTime::currentDateTime().toString(dateFormat).replace(':','.') + " " + dst.fileName();
	if(!fileToReplace.copy(backupFile)) QMessageBox::information(nullptr,"Ошибка","Не удалось создать backup-файл" + backupFile);
	else
	{
		if(!fileToReplace.remove()) QMessageBox::information(nullptr,"Ошибка","Не удалось удалить файл " + fileToReplace.fileName());
		if(!QFile::copy(src.filePath(),dst.filePath()))
			QMessageBox::information(nullptr,"Ошибка","Не удалось создать файл " + dst.fileName());
	}
}

void MyQFileDir::ReplaceFilesWithBackup(const QFileInfoList & filesToReplace, const QFileInfo & fileSrc, const QString & backupPath)
{
	// формруем QString с именами файлов, которые будут заменены
	QString filestpReplaceStr;
	QString dateFormat = "yyyy.MM.dd hh:mm:ss:zzz";
	for(auto &f:filesToReplace)
	{
		QString fileStrPlus = f.filePath();
		filestpReplaceStr += fileStrPlus + "    (" + f.lastModified().toString(dateFormat) + ")\n";
	}

	QString replaceFileStr = fileSrc.filePath() + "    (" + fileSrc.lastModified().toString(dateFormat) + ")";
	if(QMessageBox::question(nullptr, "Замена файлов", "Заменить файлы:\n" + filestpReplaceStr + "\nфайлом:\n" + replaceFileStr
							 + "?\n(Резервные копии будут сохранены)",
							 QMessageBox::Yes|QMessageBox::No) == QMessageBox::Yes)
	{
		for(auto &f:filesToReplace)
		{
			ReplaceFileWithBackup(fileSrc, f, backupPath);
		}
	}
}

QStringList MyQFileDir::GetAllNestedDirs(QString path, QDir::Filters filters, QDir::SortFlag sort)
{
	if(!(filters & QDir::Dirs)) DO_ONCE(qdbg << "MyQFileDir::GetAllNestedDirs called without dir filter, files can be in output");

	QDir dir(path);
	QStringList res;
	QStringList subdirs = dir.entryList(filters, sort);
	for (const auto &subdir : subdirs) {
		res << path + "/" + subdir;
		res += GetAllNestedDirs(path + "/" + subdir, filters, sort);
	}
	return res;
}

QFileInfoList MyQFileDir::GetAllFiles(QString path, bool includeSubcats, const QStringList &extFilter)
{
	QDir dir(path);
	if(!dir.exists()) return {};

	QFileInfoList files = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);

	if(!extFilter.isEmpty())
	{
		auto removeRes = std::remove_if(files.begin(), files.end(),
										[&extFilter](const QFileInfo &fi){ return !extFilter.contains(fi.suffix()); });
		files.erase(removeRes, files.end());
	}

	if(includeSubcats)
	{
		QStringList subdirs = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
		for (const auto &subdir : subdirs)
		{
			files += GetAllFiles(path + "/" + subdir, includeSubcats, extFilter);
		}
	}

	return files;
}

QStringList MyQFileDir::FileInfoListToStrList(const QFileInfoList &fileInfoList)
{
	QStringList filesList;
	for(auto &fi:fileInfoList) filesList+= fi.filePath();
	return filesList;
}

QFileInfoList MyQFileDir::StrListToFileInfoList(const QStringList &filesList)
{
	QFileInfoList filesInfoList;
	for(auto &file:filesList) filesInfoList.push_back(QFileInfo(file));
	return filesInfoList;
}

bool MyQFileDir::CopyDirectory(QString srcDirectory, QString pathDestination, QString newName, MyQFileDir::cbProgress_t progress)
{
	QDir srcDir(srcDirectory);

	if(!srcDir.exists()) { qWarning() << "CopyDirectory: " + srcDirectory + " not exists"; return false; }
	if(!QDir(pathDestination).exists()) { qWarning() << "CopyDirectory: " + pathDestination + " not exists"; return false; }

	if(newName.isEmpty()) newName = srcDir.dirName();

	QString newDirectoryStr = pathDestination + "/" + newName;

	if(!QDir().exists(newDirectoryStr))
		if(!QDir().mkdir(newDirectoryStr)) { qWarning() << "CopyDirectory: can't create dir " + newDirectoryStr; return false; }

	int i=0;
	QDir currentDir(newDirectoryStr);
	QDirIterator it(srcDirectory, QStringList(), QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
	while(it.hasNext())
	{
		auto fileOrDir = it.next();
		QDir copyingDir(fileOrDir);
		if(copyingDir.exists())
		{
			QString newDirStr = newDirectoryStr + QString(fileOrDir).remove(0,srcDirectory.length());
			currentDir.setPath(newDirStr);
			if(!currentDir.exists())
			{
				if(!QDir().mkdir(newDirStr))
				{
					qWarning() << "CopyDirectory: can't create subdir " + currentDir.path();
					return false;
				}
			}
		}
		else
		{
			QFile srcFile(fileOrDir);
			if(srcFile.exists())
			{
				QFile dstFile(newDirectoryStr + QString(fileOrDir).remove(0,srcDirectory.length()));
				if(dstFile.exists())
				{
					if(!dstFile.remove())
					{
						qWarning() << "CopyDirectory: can't delete existing dst file " + fileOrDir;
						return false;
					}
				}

				if(!srcFile.copy(dstFile.fileName()))
				{
					qWarning() << "CopyDirectory: can't copy srcFile to dst file " + fileOrDir;
				}
			}
			else
			{
				qWarning() << "CopyDirectory: src file not exists " + fileOrDir;
				return false;
			}
		}
		if(progress) progress(++i);
	}
	return true;
}

bool MyQFileDir::WriteFile(const QString & fileName, const QString & content, const char * encoding)
{
	QFile file(fileName);
	if(file.open(QFile::WriteOnly))
	{
		QTextStream stream(&file);

		if(encoding != nullptr && strcmp(encoding, "") != 0)
		{
			if(auto codec = QTextCodec::codecForName(encoding)) stream.setCodec(codec);
			else
			{
				qCritical() << QString("MyQFileDir::WriteFile unknown codec [") +encoding+"]";
				return false;
			}
		}

		stream << content;
		return true;
	}
	qCritical() << "MyQFileDir::WriteFile can't open file ["+fileName+"]";
	return false;
}

bool MyQFileDir::AppendFile(const QString & fileName, const QString & content, const char * encoding)
{
	QFile file(fileName);
	if(file.open(QFile::Append))
	{
		QTextStream stream(&file);

		if(encoding != nullptr && strcmp(encoding, "") != 0)
		{
			if(auto codec = QTextCodec::codecForName(encoding)) stream.setCodec(codec);
			else
			{
				qCritical() << QString("MyQFileDir::WriteFile unknown codec [") +encoding+"]";
				return false;
			}
		}

		stream << content;
		return true;
	}
	qCritical() << "MyQFileDir::AppendFile can't open file ["+fileName+"]";
	return false;
}

QString MyQFileDir::ReadFile1(const QString & fileName, const char * encoding, bool * success)
{
	if(success) *success = true;
	QFile file(fileName);
	if(file.open(QFile::ReadOnly))
	{
		QTextStream stream(&file);

		if(encoding != nullptr && strcmp(encoding, "") != 0)
		{
			if(auto codec = QTextCodec::codecForName(encoding)) stream.setCodec(codec);
			else
			{
				qCritical() << QString("MyQFileDir::WriteFile unknown codec [") +encoding+"]";
				return "";
			}
		}

		return stream.readAll();
	}
	if(success) *success = false;
	qCritical() << "MyQFileDir::ReadFile1 can't open file ["+fileName+"]";
	return "";
}

MyQFileDir::ReadResult MyQFileDir::ReadFile2(const QString & fileName, const char * encoding)
{
	QFile file(fileName);
	if(file.open(QFile::ReadOnly))
	{
		QTextStream stream(&file);

		if(encoding != nullptr && strcmp(encoding, "") != 0)
		{
			if(auto codec = QTextCodec::codecForName(encoding)) stream.setCodec(codec);
			else
			{
				qCritical() << QString("MyQFileDir::WriteFile unknown codec [") +encoding+"]";
				return { false, "" };
			}
		}

		return { true, stream.readAll() };
	}
	qCritical() << "MyQFileDir::ReadFile2 can't open file ["+fileName+"]";
	return { false, "" };
}

bool MyQFileDir::CopyFileWithReplace(const QString & fileSrc, const QString & fileDst)
{
	if(QFileInfo fileDstInfo(fileDst); fileDstInfo.exists())
	{
		if(fileDstInfo.isFile())
		{
			if(!QFile::remove(fileDst))
			{
				qDebug() << "MyQFileDir::CopyFileWithReplace can't remove existing dst [" + fileDst + "]";
				return false;
			}
		}
		else
		{
			qDebug() << "MyQFileDir::CopyFileWithReplace existing dst is not file [" + fileDst + "]";
			return false;
		}
	}

	if(!QFile::copy(fileSrc, fileDst))
	{
		qDebug() << "MyQFileDir::CopyFileWithReplace can't copy ["+fileSrc+"] to ["+fileDst+"]";
		return false;
	}

	return true;
}

std::pair<bool, QString> MyQFileDir::FileDateStampCheck(QString file, int daysInterval)
{
	QString error;
	QFileInfo fi(file);
	if(!fi.exists()) return { true, "" };

	auto readRes = MyQFileDir::ReadFile2(file);
	if(readRes.success)
	{
		QDate compacted = QDate::fromString(readRes.content, DateFormat);
		bool res = (compacted.daysTo(QDate::currentDate()) >= daysInterval);
		return { res, "" };
	}
	else
	{
		return { true, "Error reading db compacted file "+file };
	}
}

bool MyQFileDir::FileDateStampWriteCurrentDate(QString file)
{
	return MyQFileDir::WriteFile(file, QDate::currentDate().toString(DateFormat));
}

//------------------------------------------------------------------------------------------------------------------------------------------
#endif
