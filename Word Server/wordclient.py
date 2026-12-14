import sys
import socket

# How many bytes is the word length?
WORD_LEN_SIZE = 2

def usage():
    print("usage: wordclient.py server port", file=sys.stderr)

packet_buffer = b''

def get_next_word_packet(s):
    """
    Return the next word packet from the stream.

    The word packet consists of the encoded word length followed by the
    UTF-8-encoded word.

    Returns None if there are no more words, i.e. the server has hung
    up.
    """

    # TODO -- Write me!

    global packet_buffer

    while len(packet_buffer) < WORD_LEN_SIZE:
        bytes_recieved = s.recv(1024)
        if not bytes_recieved:      # server has closed the connection
            return None
        packet_buffer += bytes_recieved

    length = int.from_bytes(packet_buffer[:WORD_LEN_SIZE], 'big')
    total = WORD_LEN_SIZE + length

    # read until we have the whole word
    while len(packet_buffer) < total:
        bytes_received = s.recv(1024)
        if not bytes_received:      # server has closed the connection
            return None
        packet_buffer += bytes_received

    word_packet = packet_buffer[:total]
    packet_buffer = packet_buffer[total:]

    return word_packet
    

def extract_word(word_packet):
    """
    Extract a word from a word packet.

    word_packet: a word packet consisting of the encoded word length
    followed by the UTF-8 word.

    Returns the word decoded as a string.
    """

    # TODO -- Write me!

    length = int.from_bytes(word_packet[:WORD_LEN_SIZE], 'big')
    word_bytes = word_packet[WORD_LEN_SIZE:WORD_LEN_SIZE + length]
    return word_bytes.decode('utf-8')


# Do not modify:
def main(argv):
    try:
        host = argv[1]
        port = int(argv[2])
    except:
        usage()
        return 1

    s = socket.socket()
    s.connect((host, port))
    print("Getting words:")

    while True:
        word_packet = get_next_word_packet(s)

        if word_packet is None:
            break

        word = extract_word(word_packet)
        print(f"    {word}")

    s.close()

if __name__ == "__main__":
    sys.exit(main(sys.argv))