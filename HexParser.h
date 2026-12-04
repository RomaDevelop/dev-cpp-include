#ifndef ParseHex_H
#define ParseHex_H

#include <map>

#include <QString>

#include "MyQFileDir.h"

struct HexParser
{
	using MapAdressesInsructions = std::map<uint32_t,uint32_t>;
	struct ParseResult { QString error; MapAdressesInsructions data; };
	inline static ParseResult ParseHexFile(const QString &file);

	inline static bool CheckSumForHexRow(const QString& line);

	inline static uint16_t CalcByteCrc(uint16_t CrcOld, uint8_t Byte);
};


HexParser::ParseResult HexParser::ParseHexFile(const QString & file)
{
	// https://microsin.net/programming/pc/intel-hex-file-format.html?ysclid=m6ixn3tdg4403881195

	auto readRes = MyQFileDir::ReadFile2(file);
	if(!readRes.success) { return {"Error reading file", {}}; }

	ParseResult result;

	QStringList lines = readRes.content.split("\n");
	for(auto &line:lines) if(line.endsWith('\r')) line.chop(1);

	int line_n = 1;
	const QString dataMarker = "00";
	const QString adressHmarker = "04";

	QString adressH;
	QString data;

	const uint32_t maxValue = 0xFFFFFF;

	auto Error = [](QString text, int line_n, QString line){
		return text+" on line #" + QSn(line_n) + " ("+line+")";
	};

	for(auto &line:lines)
	{
		if(!CheckSumForHexRow(line)) return { Error("checksum error", line_n, line), {} };

		auto byteSizeRef = line.midRef(1, 2);
		//qdbg << byteSize;
		auto adressLref = line.midRef(3, 4);
		//qdbg << adressL;
		auto rowTypeRef = line.midRef(7, 2);
		//qdbg << rowType;
		auto adressH_or_dataRef = line.midRef(9, byteSizeRef.toUShort(nullptr,16)*2);
		//qdbg << adressHorData;
		auto ksRef = line.rightRef(2);
		//qdbg << ks;

		if(rowTypeRef == dataMarker) data = adressH_or_dataRef.toString();
		else if(rowTypeRef == adressHmarker) adressH = adressH_or_dataRef.toString();
		else if(rowTypeRef == "01") break;
		else return { Error("wrong row type ["+rowTypeRef.toString()+"]", line_n, line), {} };

		if(rowTypeRef == dataMarker)
		{
			bool needNextAdress = false;
			uint32_t prevAdress;
			while(!data.isEmpty())
			{
				if(data.size() < 8) return { Error("wrong data field, size = "+QSn(data.size()), line_n, line), {} };

				QString dataFragment = data.left(6);
				data.remove(0,8);

				QChar temp1 = dataFragment[0];
				QChar temp2 = dataFragment[1];
				dataFragment[0] = dataFragment[4];
				dataFragment[1] = dataFragment[5];
				dataFragment[4] = temp1;
				dataFragment[5] = temp2;

				bool ok1 = true, ok2 = true;

				uint32_t adress;
				if(!needNextAdress) adress = QString(adressH + adressLref).toUInt(&ok1, 16) >> 1; // сдвиг вправо = деление на 2
				else adress = prevAdress + 2;

				uint32_t instruction = dataFragment.toUInt(&ok2, 16);

				if(!ok1) return { Error("invalid adress: "+adressH + "+" + adressLref, line_n, line), {} };
				if(!ok2) return { Error("invalid data: "+dataFragment, line_n, line), {} };
				if(adress > maxValue) return { Error("too big adress: "+QSn(adress, 16), line_n, line), {} };
				if(instruction > maxValue) return { Error("too big value: "+QSn(instruction, 16), line_n, line), {} };

				result.data[adress] = instruction;

				prevAdress = adress;
				needNextAdress = true;
			}
		}

		line_n++;
	}

	return result;
}

bool HexParser::CheckSumForHexRow(const QString & line)
{
	if(line.size() % 2 != 1) return false;
	uchar crcacc = 0;
	for(int i=1; i<line.size(); i+=2)
		crcacc += QStringRef(&line,i,2).toUShort(nullptr,16);
	return crcacc == 0;
}

uint16_t HexParser::CalcByteCrc(uint16_t CrcOld, uint8_t Byte)
{
	/*
		---------------------------------------------------------------
		Ссылка на онлайн расчёт CRC-16 / MODBUS:
		---------------------------------------------------------------
		https://crccalc.com/?crc=0100%200100%200000%200000%200000%200000%200000%200000%200000%200000&method=CRC-16/MODBUS&datatype=hex&outtype=hex
		*/

	int16_t result;

	uint16_t crc;
	int16_t i;

	crc = CrcOld;
	crc ^= Byte;

	for (i = 8; i != 0; i--)
	{
		if ((crc & 0x0001) != 0)
		{
			crc >>= 1;
			crc ^= 0xA001;
		}
		else
		{
			crc >>= 1;
		}
	}

	result = crc;

	return result;
}

#endif
