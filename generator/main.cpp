/****************************************************************************
**
** Copyright (C) 2008-2009 Nokia Corporation and/or its subsidiary(-ies).
** All rights reserved.
** Contact: Nokia Corporation (qt-info@nokia.com)
**
** This file is part of the Qt Script Generator project on Qt Labs.
**
** $QT_BEGIN_LICENSE:LGPL$
** No Commercial Usage
** This file contains pre-release code and may not be distributed.
** You may use this file in accordance with the terms and conditions
** contained in the Technology Preview License Agreement accompanying
** this package.
**
** GNU Lesser General Public License Usage
** Alternatively, this file may be used under the terms of the GNU Lesser
** General Public License version 2.1 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU Lesser General Public License version 2.1 requirements
** will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
**
** In addition, as a special exception, Nokia gives you certain additional
** rights.  These rights are described in the Nokia Qt LGPL Exception
** version 1.1, included in the file LGPL_EXCEPTION.txt in this package.
**
** If you have questions regarding the use of this file, please contact
** Nokia at qt-info@nokia.com.
**
**
**
**
**
**
**
**
** $QT_END_LICENSE$
**
****************************************************************************/

#include "main.h"
#include "asttoxml.h"
#include "reporthandler.h"
#include "typesystem.h"
#include "generatorset.h"
#include "fileout.h"

#include <QDir>
#include <cstdlib>

void displayHelp(GeneratorSet *generatorSet, int exitStatus);

#include <QDebug>
#include <QRegularExpression>
int main(int argc, char *argv[])
{ 
	 // �����ȴ���ʵ����
    QCoreApplication app(argc, argv); 
    
    GeneratorSet *gs = GeneratorSet::getInstance();

    // �޸�Ϊ���ļ�ϵͳ������Դ Added at 2025-04-03 by Lusp
    //QString default_file = ":/trolltech/generator/qtscript_masterinclude.h";
    //QString default_system = ":/trolltech/generator/build_all.txt";
    
    QString appDir = QCoreApplication::applicationDirPath();
    qWarning() << "appDir=" << appDir;
    QString default_file = appDir + "/data/qtscript_masterinclude.h";
    QString default_system = appDir + "/data/build_all.txt";

    // �����Դ�ļ����
    auto checkResourceFile = [](const QString &path) -> QString {
        if (path.isEmpty()) return path;
        if (QFile::exists(path)) return path;
        
        // ���Ի��˵�Ƕ��ʽ��Դ
        QString embeddedPath = ":/trolltech/generator/" + QFileInfo(path).fileName();
        if (QFile(embeddedPath).exists()) {
            qWarning() << "Using embedded resource instead of:" << path;
            return embeddedPath;
        }
        return path;
    };
    // end 2025-04-03
    
    QString fileName;
    QString typesystemFileName;
    QString pp_file = ".preprocessed.tmp";
    QStringList rebuild_classes;
     
    QMap<QString, QString> args;

    int argNum = 0;
    for (int i=1; i<argc; ++i) {
        QString arg(argv[i]);
        arg = arg.trimmed();
        if( arg.startsWith("--") ) {
            int split = arg.indexOf("=");
            if( split > 0 )
                args[arg.mid(2).left(split-2)] = arg.mid(split + 1).trimmed();
            else
                args[arg.mid(2)] = QString();
        } else if( arg.startsWith("-")) {
            args[arg.mid(1)] = QString();
        } else {
            argNum++;
            args[QString("arg-%1").arg(argNum)] = arg;
        }
    }
    
    if (args.contains("help") || args.contains("h") || args.contains("?"))
        displayHelp(gs, EXIT_SUCCESS);

    if (args.contains("no-suppress-warnings")) {
        TypeDatabase *db = TypeDatabase::instance();
        db->setSuppressWarnings(false);
    }
        
    if (args.contains("debug-level")) {
        QString level = args.value("debug-level");
        if (level == "sparse")
            ReportHandler::setDebugLevel(ReportHandler::SparseDebug);
        else if (level == "medium")
            ReportHandler::setDebugLevel(ReportHandler::MediumDebug);
        else if (level == "full")
            ReportHandler::setDebugLevel(ReportHandler::FullDebug);
    }      

    if (args.contains("dummy")) {
        FileOut::dummy = true;
    }

    if (args.contains("diff")) {
        FileOut::diff = true;
    }

    if (args.contains("license"))
        FileOut::license = true;

    if (args.contains("rebuild-only")) {
        QStringList classes = args.value("rebuild-only").split(",", Qt::SkipEmptyParts);
        TypeDatabase::instance()->setRebuildClasses(classes);
    }

	  // Modified at 2025-04-03 by Lusp
    /* fileName = args.value("arg-1");
    typesystemFileName = args.value("arg-2");
    */
    fileName = checkResourceFile(args.value("arg-1", default_file));
    typesystemFileName = checkResourceFile(args.value("arg-2", default_system));
    if (!QFile::exists(fileName) || !QFile::exists(typesystemFileName)) {
    qCritical() << "Missing required files:";
    qCritical() << "  Header file:" << fileName;
    qCritical() << "  Typesystem file:" << typesystemFileName;
    qCritical() << "Search paths tried:";
    qCritical() << "  -" << appDir + "/data/";
    qCritical() << "  - Embedded resources";
    displayHelp(gs, EXIT_FAILURE);
}
    // end 2025-04-03
    
    if (args.contains("arg-3"))
        displayHelp(gs, EXIT_FAILURE);

    if (fileName.isEmpty())
        fileName = default_file;

    if (typesystemFileName.isEmpty())
        typesystemFileName = default_system;

    if (fileName.isEmpty() || typesystemFileName.isEmpty() )
        displayHelp(gs, EXIT_FAILURE);

    if (!gs->readParameters(args))
        displayHelp(gs, EXIT_FAILURE);

    printf("Please wait while source files are being generated...\n");

    if (!TypeDatabase::instance()->parseFile(typesystemFileName))
        qFatal("Cannot parse file: '%s'", qPrintable(typesystemFileName));

    if (!Preprocess::preprocess(fileName, pp_file, args.value("include-paths"))) {
        fprintf(stderr, "Preprocessor failed on file: '%s'\n", qPrintable(fileName));
        return 1;
    }

    // Qt 5.15 fix: the legacy rpp preprocessor does not rescan function-like
    // macros after token pasting, so QT_DEPRECATED_VERSION_X_5(15) etc.
    // survive as literal invocations inside class heads (e.g. the whole SAX
    // section of qxml.h), and the parser then silently drops those classes
    // (e.g. QXmlDefaultHandler, needed by QCAD's SVG importer). Strip the
    // leftovers from the preprocessed stream before parsing.
    //
    // Qt 6 addition: the same rpp paste bug leaks MAKE_ADL_TEST(begin) after
    // each expansion of qspan.h's MAKE_ADL_TEST macro (the expansion itself is
    // emitted correctly, then the original invocation leaks literally). A bare
    // IDENT(arg) statement desyncs the legacy parser and silently drops every
    // class parsed afterwards (QFileDevice, QFile, QCryptographicHash, ...).
    //
    // Qt 6 addition: rpp has no variadic-macro support, so QT6_ONLY(...),
    // QT7_ONLY(...) and anything built on them (QT6_CALL_NEW_OVERLOAD etc.)
    // survive preprocessing literally and break parsing of the surrounding
    // declarations (e.g. class QT6_ONLY() QIPv6Address). Expand them textually
    // here: QT6_ONLY keeps its arguments (we target Qt 6), QT7_ONLY drops them.
    // Parenthesis-aware so nested calls (QT6_ONLY(, QT6_DECL_NEW_OVERLOAD),
    // QT6_ONLY(QT_WARNING_DISABLE_MSVC(4275))) resolve correctly.
    {
        QFile pp(pp_file);
        if (pp.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString code = QString::fromLatin1(pp.readAll());
            pp.close();
            QRegularExpression leftover(
                "\\bQT_DEPRECATED_VERSION(_X)?_5\\s*\\(\\s*\\d+\\s*\\)\\s*");
            QString cleaned = code;
            cleaned.remove(leftover);
            // Qt 6 addition: Qt 6 spells the same macro through a second paste
            // level, QT_DEPRECATED_VERSION_X(6, 0, "text") ->
            // QT_DEPRECATED_VERSION_X_6_0("text"), which the Qt 5 pattern above
            // never matches. The Qt 6.12 QtCore headers alone leak a dozen of
            // them, each one right in front of a member declaration
            // (QKeyCombination::operator int(), makeReadyFuture(), ...). Remove
            // the invocation whole, string- and paren-aware: one leaked
            // IDENT("...") in a declaration list desynchronises the legacy
            // parser and silently drops what follows.
            {
                const QString name = QLatin1String("QT_DEPRECATED_VERSION");
                int pos = 0;
                while ((pos = cleaned.indexOf(name, pos)) != -1) {
                    if (pos > 0 && (cleaned.at(pos - 1).isLetterOrNumber()
                                    || cleaned.at(pos - 1) == QLatin1Char('_'))) {
                        pos += name.length();
                        continue;
                    }
                    // The pasted suffix (_X_6_0, _6_10, ...) follows the name.
                    int i = pos + name.length();
                    while (i < cleaned.length()
                           && (cleaned.at(i).isLetterOrNumber() || cleaned.at(i) == QLatin1Char('_')))
                        ++i;
                    int open = i;
                    while (open < cleaned.length() && cleaned.at(open).isSpace())
                        ++open;
                    if (open >= cleaned.length() || cleaned.at(open) != QLatin1Char('(')) {
                        pos = i;
                        continue;
                    }
                    int depth = 0;
                    bool inString = false;
                    int j = open;
                    for (; j < cleaned.length(); ++j) {
                        const QChar c = cleaned.at(j);
                        if (inString) {
                            if (c == QLatin1Char('\\'))
                                ++j;
                            else if (c == QLatin1Char('"'))
                                inString = false;
                            continue;
                        }
                        if (c == QLatin1Char('"'))
                            inString = true;
                        else if (c == QLatin1Char('('))
                            ++depth;
                        else if (c == QLatin1Char(')')) {
                            --depth;
                            if (depth == 0)
                                break;
                        }
                    }
                    if (depth != 0) {
                        pos = i;
                        continue; // unbalanced; leave alone
                    }
                    int end = j + 1;
                    while (end < cleaned.length()
                           && (cleaned.at(end) == QLatin1Char(' ') || cleaned.at(end) == QLatin1Char('\t')))
                        ++end;
                    cleaned.remove(pos, end - pos);
                }
            }
            QRegularExpression adlLeak(
                "^[ \\t]*\\bMAKE_ADL_TEST\\s*\\([^()\\n]*\\)[ \\t]*\\r?$",
                QRegularExpression::MultilineOption);
            cleaned.remove(adlLeak);
            auto expandVersionMacro = [](QString &text, const char *macro, bool keepArgs) {
                const QString name = QString::fromLatin1(macro);
                const QString open = name + QLatin1String("(");
                int pos = 0;
                while ((pos = text.indexOf(open, pos)) != -1) {
                    // Only match a whole identifier, not FooQT6_ONLY(.
                    if (pos > 0 && (text.at(pos - 1).isLetterOrNumber() || text.at(pos - 1) == QLatin1Char('_'))) {
                        pos += name.length();
                        continue;
                    }
                    int depth = 0;
                    int i = pos + name.length();
                    for (; i < text.length(); ++i) {
                        QChar c = text.at(i);
                        if (c == QLatin1Char('('))
                            ++depth;
                        else if (c == QLatin1Char(')')) {
                            --depth;
                            if (depth == 0)
                                break;
                        }
                    }
                    if (depth != 0) {
                        pos += name.length();
                        continue; // unbalanced; leave alone
                    }
                    int argsStart = pos + name.length() + 1;
                    QString args = text.mid(argsStart, i - argsStart);
                    text.replace(pos, i - pos + 1, keepArgs ? args : QString());
                    // Rescan from the same position: the inserted arguments may
                    // themselves contain a nested invocation (e.g. QT6_ONLY(,
                    // QT6_DECL_NEW_OVERLOAD)). Each pass strips one nesting
                    // level, so this terminates; skipping ahead would leave
                    // nested leftovers behind.
                }
            };
            expandVersionMacro(cleaned, "QT6_ONLY", true);
            expandVersionMacro(cleaned, "QT7_ONLY", false);
            // Qt 6: static_assert is not script API and the legacy parser
            // cannot skip it (a bare assert desyncs member parsing and drops
            // the declarations that follow, e.g. QHostAddress::protocol()).
            // Remove whole statements: static_assert(<balanced parens>);
            {
                int pos = 0;
                const QString kw = QLatin1String("static_assert(");
                while ((pos = cleaned.indexOf(kw, pos)) != -1) {
                    if (pos > 0 && (cleaned.at(pos - 1).isLetterOrNumber() || cleaned.at(pos - 1) == QLatin1Char('_'))) {
                        pos += kw.length();
                        continue;
                    }
                    int depth = 0;
                    int i = pos + kw.length() - 1;
                    for (; i < cleaned.length(); ++i) {
                        QChar c = cleaned.at(i);
                        if (c == QLatin1Char('('))
                            ++depth;
                        else if (c == QLatin1Char(')')) {
                            --depth;
                            if (depth == 0)
                                break;
                        }
                    }
                    if (depth != 0) {
                        pos += kw.length();
                        continue;
                    }
                    int end = i + 1;
                    while (end < cleaned.length() && cleaned.at(end).isSpace()
                           && cleaned.at(end) != QLatin1Char('\n'))
                        ++end;
                    if (end < cleaned.length() && cleaned.at(end) == QLatin1Char(';'))
                        ++end;
                    cleaned.remove(pos, end - pos);
                }
            }

            if (cleaned != code) {
                QFile::remove(pp_file);
                QFile out(pp_file);
                if (out.open(QIODevice::WriteOnly | QIODevice::Text)) {
                    out.write(cleaned.toLatin1());
                    out.close();
                } else {
                    // The cleaned file is the generator's whole input; parsing
                    // the stale or truncated original would produce garbage
                    // bindings. Fail like the preprocessor step above.
                    fprintf(stderr, "Cannot write cleaned preprocessor output: '%s' (%s)\n",
                            qPrintable(pp_file), qPrintable(out.errorString()));
                    return 1;
                }
            }
        }
    }

    if (args.contains("ast-to-xml")) {
	astToXML(pp_file);
	return 0;
    }

    gs->buildModel(pp_file);
    if (args.contains("dump-object-tree")) {
        gs->dumpObjectTree();
        return 0;
    }
    printf("%s\n", qPrintable(gs->generate()));

    printf("Done, %d warnings (%d known issues)\n", ReportHandler::warningCount(),
           ReportHandler::suppressedCount());
}


void displayHelp(GeneratorSet* generatorSet, int exitStatus) {
#if defined(Q_OS_WIN32)
    char path_splitter = ';';
#else
    char path_splitter = ':';
#endif
    printf("Usage:\n  generator [options] header-file typesystem-file\n\n");
    printf("Available options:\n\n");
    printf("General:\n");
    printf("  --debug-level=[sparse|medium|full]        \n"
           "  --dump-object-tree                        \n"
           "  --help, -h or -?                          \n"
           "  --no-suppress-warnings                    \n"
           "  --output-directory=[dir]                  \n"
           "  --include-paths=<path>[%c<path>%c...]     \n"
           "  --print-stdout                            \n",
           path_splitter, path_splitter);
    
    printf("%s", qPrintable( generatorSet->usage()));
    exit(exitStatus);
}