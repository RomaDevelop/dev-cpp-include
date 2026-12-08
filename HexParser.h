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

	///\brief Проверяет корректность строки из hex-файла
	/// Проверяет минимальную длину, нечётность длины, начальный символ,
	/// контрольную сумму, конвертацию символов в 16-ричные значения
	inline static bool CheckHexRow(const QString& line);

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
	while(lines.endsWith("")) lines.removeLast();

	if(!lines.endsWith(":00000001FF")) { return {"File doesn't ends with EOF marker", {}}; }
	lines.removeLast();
	if(lines.empty()) { return {"File contains only EOF marker", {}}; }

	int line_n = 0;
	QString adressH = "0000";
	const QString dataMarker = "00";
	const QString adressHmarker = "04";
	const uint32_t maxInstruction = 0xFFFFFF; // 24 бита для PIC24/dsPIC
	const uint32_t maxAddress = 0xFFFFFF; // в нашем случае 24 бита

	auto Error = [](QString text, int line_n, QString line){
		return text+" on line #" + QSn(line_n) + " ("+line+")";
	};

	for (const auto &line : lines)
	{
		line_n++;

		if (!CheckHexRow(line))
			return { Error("CheckHexRow error", line_n, line), {} };

		// далее проверять конвертацию в toUShort и toUInt не требуется, поскольку проверено в CheckHexRow

		uint16_t byteSize = line.midRef(1, 2).toUShort(nullptr, 16);
		uint16_t addrL = line.midRef(3, 4).toUShort(nullptr, 16);
		auto rowTypeRef = line.midRef(7, 2);

		if (line.size() < 11 + byteSize * 2)
			return { Error("corrupted line format", line_n, line), {} };

		auto payloadRef = line.midRef(9, byteSize * 2);

		if (rowTypeRef == adressHmarker)
		{
			if (byteSize != 2)
				return { Error("invalid extended address size", line_n, line), {} };
			adressH = payloadRef.toString();
		}
		else if (rowTypeRef == dataMarker)
		{
			if (byteSize % 4 != 0)
				return { Error("wrong data field, size = " + QSn(byteSize), line_n, line), {} };

			uint32_t baseAddrH = adressH.toUInt(nullptr, 16) << 16;

			for (int offset = 0; offset < byteSize; offset += 4)
			{
				// Извлекаем 24-битное (3-байтовое) число из hex-строки с конвертацией Little-Endian -> Big-Endian.
				// 1. Умножаем offset на 2, так как один байт кодируется двумя hex-символами.
				// 2. Читаем байты в обратном порядке (от старшего к младшему) и склеиваем их:
				//    - [offset * 2 + 4] -> 3-й (старший) байт
				//    - [offset * 2 + 2] -> 2-й (средний) байт
				//    - [offset * 2 + 0] -> 1-й (младший) байт
				// 3. Четвертый, фантомный байт (00) по смещению [offset * 2 + 6] игнорируется.
				QString wordHex =
						  payloadRef.mid(offset * 2 + 4, 2).toString()
						+ payloadRef.mid(offset * 2 + 2, 2).toString()
						+ payloadRef.mid(offset * 2 + 0, 2).toString();

				uint32_t instruction = wordHex.toUInt(nullptr, 16);
				if (instruction > maxInstruction)
					return { Error("invalid data: " + wordHex, line_n, line), {} };

				// Считаем адрес с учетом возможного 16-битного переполнения младшей части
				uint16_t currentAddrL = static_cast<uint16_t>(addrL + offset);
				uint32_t picAddress = (baseAddrH | currentAddrL) >> 1;

				if (picAddress > maxAddress)
					return { Error("too big address: " + QSn(picAddress, 16), line_n, line), {} };

				result.data[picAddress] = instruction;
			}
		}
		else
		{
			return { Error("wrong row type [" + rowTypeRef.toString() + "]", line_n, line), {} };
		}
	}

	return result;
}

bool HexParser::CheckHexRow(const QString & line)
{
	if(line.size() < 11 || line.size() % 2 != 1) return false;
	if(line[0] != ':') return false;

	uchar crcacc = 0;
	bool ok;
	for(int i=1; i<line.size(); i+=2)
	{
		crcacc += QStringRef(&line, i, 2).toUShort(&ok, 16);
		if(!ok) return false;
	}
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
