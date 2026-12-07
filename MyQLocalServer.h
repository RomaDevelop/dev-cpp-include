#ifndef MyQLocalServer_h
#define MyQLocalServer_h

#include <set>
#include <memory>
#include <functional>

#include <QDateTime>
#include <QLocalServer>
#include <QLocalSocket>

#include "MyQShortings.h"

struct MyQLocalServer
{
	inline static std::shared_ptr<MyQLocalServer> InitServer(QString name, int waitForCheck,
											std::function<void(QByteArray data, QLocalSocket *fromClient)> incommingWorker,
											std::function<void(QString)> logWorker);

	inline static std::shared_ptr<QLocalSocket> InitSocket(QString serverName, int waitForConnected,
	                                                       std::function<void(QByteArray data)> incommingWorker,
	                                                       std::function<void()> disconnectWorker,
	                                                       std::function<void(QString)> logWorker);

	std::shared_ptr<QLocalServer> qserver;	// shared_ptr потому что конструктор перемещения не доступен
	std::map<QLocalSocket*, QDateTime> activeClients; // second = connected_time
	std::map<QDateTime, QLocalSocket*> activeClientsByConnectedTime;

	std::function<void(QLocalSocket *client)> cbClientConnected;

	std::function<void(QLocalSocket *client)> cbClientAboutToDisconnect;
	std::function<void(QLocalSocket *client)> cbClientDisconnectFinished;

	void Down() { qserver = {}; }

	bool IsUp() const { return (bool)qserver; }

	inline MyQLocalServer();
	MyQLocalServer(const MyQLocalServer&) = delete;
	MyQLocalServer& operator=(const MyQLocalServer&) = delete;
	MyQLocalServer(MyQLocalServer&&) = delete;
	MyQLocalServer& operator=(MyQLocalServer&&) = delete;

	static void Log(const std::function<void(QString)> &logWorker, const QString &log)
	{
		if(logWorker) logWorker(log);
		else qDebug() << log;
	}

	inline static const QString error_connection_starting = QStringLiteral("MyQLocalServer::InitSocket error: connection to server ");
	inline static const QString log_client_disconnected = QStringLiteral("MyQLocalServer::InitSocket log: client disconnected from ");
};

//--------------------------------------------------------------------------------------------------------------------------

MyQLocalServer::MyQLocalServer():
	qserver { std::make_shared<QLocalServer>() }
{

}

std::shared_ptr<MyQLocalServer> MyQLocalServer::InitServer(QString name, int waitForCheck,
									std::function<void(QByteArray data, QLocalSocket *fromClient)> incommingWorker,
									std::function<void(QString)> logWorker)
{
	if(!incommingWorker) {
		Log(logWorker, "QLocalServer::InitServer invalid incommingWorker");
	}

	/// Check for existance of server with specified name.
	/// Tryes to init socket, if success - server already exists, return null.
	/// This check is necessary, because QLocalServer::listen(name) returnes true always (Windows 10 checked),
	/// and QLocalServer::removeServer "On Windows, this function does nothing".
	auto clientCheck = InitSocket(name, waitForCheck, [](QByteArray){}, [](){}, [](QString){});
	if(clientCheck)
	{
		Log(logWorker, "QLocalServer::InitServer error: server "+name+" already exists");
		return {};
	}

	std::shared_ptr<MyQLocalServer> server (new MyQLocalServer);

	MyQLocalServer *serverPtr = server.get();
	QLocalServer *qserverPtr = server->qserver.get();
	if (!qserverPtr->listen(name)) {  // Имя канала (на Windows: \\.\pipe\%name%)
		Log(logWorker, "QLocalServer "+name+" creations error: " + qserverPtr->errorString());
		return {};
	}

	// Обработка нового подключения
	QObject::connect(qserverPtr, &QLocalServer::newConnection, qserverPtr,
			[serverPtr, qserverPtr, incommingWorker, logWorker, name]()
	{
		QLocalSocket *client = qserverPtr->nextPendingConnection();

		auto dt = QDateTime::currentDateTime();
		serverPtr->activeClients.insert({client, dt});
		serverPtr->activeClientsByConnectedTime.insert({dt, client});

		Log(logWorker, "client connected to " + name);

		// Подключение обработчика чтения данных от клиента
		QObject::connect(client, &QLocalSocket::readyRead, qserverPtr, [client, incommingWorker]() {
			QByteArray data = client->readAll();
			if(incommingWorker) incommingWorker(std::move(data), client);
		});

		// Подключение обработчика отключения клиента
		QObject::connect(client, &QLocalSocket::disconnected, qserverPtr, [serverPtr, client, logWorker, name]() {

			if(serverPtr->cbClientAboutToDisconnect) serverPtr->cbClientAboutToDisconnect(client);

			auto dtConnedcted = serverPtr->activeClients[client];
			serverPtr->activeClients.erase(client);
			auto findRes = serverPtr->activeClientsByConnectedTime.find(dtConnedcted);
			if(findRes != serverPtr->activeClientsByConnectedTime.end())
			{
				serverPtr->activeClientsByConnectedTime.erase(dtConnedcted);
			}
			else
			{
				Log(logWorker, "not found in map activeClientsByConnectedTime by "+dtConnedcted.toString());
				for(auto &node:serverPtr->activeClientsByConnectedTime)
				{
					if(node.second == client)
					{
						serverPtr->activeClientsByConnectedTime.erase(node.first);
						Log(logWorker, "found in cycle, date was activeClientsByConnectedTime by "+node.first.toString());
						break;
					}
				}
				Log(logWorker, "not found in map activeClientsByConnectedTime even by cycle");
			}

			client->deleteLater();
			Log(logWorker, "client 0x"+QSn((uintptr_t)client, 16)+" disconnected from " + name);

			if(serverPtr->cbClientDisconnectFinished) serverPtr->cbClientDisconnectFinished(client);
		});

		if(serverPtr->cbClientConnected) serverPtr->cbClientConnected(client);
	});

	QObject::connect(qserverPtr, &QObject::destroyed, qserverPtr, [name, logWorker]() {
		Log(logWorker, "QLocalServer " + name + " destroyed");
	});

	return server;
}

std::shared_ptr<QLocalSocket> MyQLocalServer::InitSocket(QString serverName, int waitForConnected,
                                                         std::function<void(QByteArray)> incommingWorker,
                                                         std::function<void()> disconnectWorker,
                                                         std::function<void(QString)> logWorker)
{
	if(!incommingWorker) {
		Log(logWorker, "MyQLocalServer::InitSocket invalid incommingWorker");
	}

	std::shared_ptr<QLocalSocket> socket(new QLocalSocket);
	socket->connectToServer(serverName);  // Имя канала

	if (!socket->waitForConnected(waitForConnected)) {
		Log(logWorker, error_connection_starting+serverName+": " + socket->errorString());
		return nullptr;
	}

	if (incommingWorker) {
		QObject::connect(socket.get(), &QLocalSocket::readyRead, [socket = socket.get(), incommingWorker]() {
			// Читаем все доступные данные из сокета
			QByteArray data = socket->readAll();
			if (!data.isEmpty()) {
				incommingWorker(std::move(data));
			}
		});
	}

	QObject::connect(socket.get(), &QLocalSocket::disconnected, [logWorker, serverName, disconnectWorker](){
		Log(logWorker, log_client_disconnected + serverName);
		if(disconnectWorker) disconnectWorker();
	});

	return socket;
}

//--------------------------------------------------------------------------------------------------------------------------
#endif
//--------------------------------------------------------------------------------------------------------------------------
