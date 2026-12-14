def conv_to_bytestr(src, dest):
    a, b, c, d = int(src.split(".")[0]), int(src.split(".")[1]), int(src.split(".")[2]), int(src.split(".")[3])
    source_bytestring = a.to_bytes(1, "big") + b.to_bytes(1, "big") + c.to_bytes(1, "big") + d.to_bytes(1, "big")

    p, q, r, s = int(dest.split(".")[0]), int(dest.split(".")[1]), int(dest.split(".")[2]), int(dest.split(".")[3])
    dest_bytestring = p.to_bytes(1, "big") + q.to_bytes(1, "big") + r.to_bytes(1, "big") + s.to_bytes(1, "big")

    return source_bytestring, dest_bytestring


def calc_checksum(ip_header, tcp_data):
    data = ip_header + tcp_data
    total = 0

    # for each 16 bit word in the data, total+= word, total = (total & 0xffff) + (total >> 16)
    for i in range(0, len(data), 2):
        word = int.from_bytes(data[i:i + 2], "big")
        total += word
        total = (total & 0xffff) + (total >> 16)

    return (~total) & 0xffff


def main():
    for i in range(10):
        with open(f"./tcp_data/tcp_addrs_{i}.txt", "r") as f_txt, open(f"./tcp_data/tcp_data_{i}.dat", "rb") as f_dat:
            # read from the file
            line = f_txt.readline()
            source, dest = line.strip().split(" ")
            tcp_data = f_dat.read()
            tcp_length = len(tcp_data)

            # calcultaing the bytestrings
            source_bytestr, dest_bytestr = conv_to_bytestr(source, dest)
            zero_bytestr = b"\x00"
            protocol_bytestr = b"\x06"
            tcp_length_bytestr = tcp_length.to_bytes(2, "big")

            ip_header = source_bytestr + dest_bytestr + zero_bytestr + protocol_bytestr + tcp_length_bytestr
            tcp_checksum = int.from_bytes(tcp_data[16:18], "big")           # found checksum in the TCP header
            tcp_zeroed_checksum = tcp_data[:16] + b"\x00\x00" + tcp_data[18:]

            # if a segment contains an odd number of bytes, we need to add a padding byte to the end of the segment
            if len(tcp_zeroed_checksum) % 2 != 0:
                tcp_zeroed_checksum += b"\x00"

            data = ip_header + tcp_zeroed_checksum
            checksum = calc_checksum(ip_header, tcp_zeroed_checksum)

            if (checksum == tcp_checksum):
                print("PASS")
            else:
                print("FAIL")


main()