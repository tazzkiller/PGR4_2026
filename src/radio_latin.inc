// Made by tools/radio_latin.py: characters of the other alphabets in Latin letters, by Unicode's own rules
// (CLDR transliteration "Any-Latin; Latin-ASCII", Unicode License V3). kLatinRuns: characters that follow each
// other from the first, the text of each and a line feed; \1 first: a vowel sign of India, in the place of the
// "a" before it. kLatinPairs: what two say together, in order. The Korean syllables are made of their letters.
#pragma once

namespace pgr4 {
struct LatinRun {
  char16_t first;
  const char* texts;
};
inline constexpr LatinRun kLatinRuns[] = {
    {0x00A1, "!\n"},
    {0x00A9, "(C)\n"},
    {0x00AB, "<<\n"},
    {0x00AD, "-\n(R)\n"},
    {0x00B1, "+/-\n"},
    {0x00BB, ">>\n 1/4\n 1/2\n 3/4\n\?\nA\nA\nA\nA\nA\nA\nAE\nC\nE\nE\nE\nE\nI\nI\nI\nI\nD\nN\nO\nO\nO\nO\nO\n*\nO\n"
     "U\nU\nU\nU\nY\nTH\nss\na\na\na\na\na\na\nae\nc\ne\ne\ne\ne\ni\ni\ni\ni\nd\nn\no\no\no\no\no\n/\no\nu\n"
     "u\nu\nu\ny\nth\ny\nA\na\nA\na\nA\na\nC\nc\nC\nc\nC\nc\nC\nc\nD\nd\nD\nd\nE\ne\nE\ne\nE\ne\nE\ne\nE\ne\n"
     "G\ng\nG\ng\nG\ng\nG\ng\nH\nh\nH\nh\nI\ni\nI\ni\nI\ni\nI\ni\nI\ni\nIJ\nij\nJ\nj\nK\nk\nq\nL\nl\nL\nl\nL\n"
     "l\nL\nl\nL\nl\nN\nn\nN\nn\nN\nn\n'n\nN\nn\nO\no\nO\no\nO\no\nOE\noe\nR\nr\nR\nr\nR\nr\nS\ns\nS\ns\nS\n"
     "s\nS\ns\nT\nt\nT\nt\nT\nt\nU\nu\nU\nu\nU\nu\nU\nu\nU\nu\nU\nu\nW\nw\nY\ny\nY\nZ\nz\nZ\nz\nZ\nz\ns\nb\n"
     "B\nB\nb\n"},
    {0x0187, "C\nc\nD\nD\nD\nd\n"},
    {0x0190, "E\nF\nf\nG\n"},
    {0x0195, "hv\nI\nI\nK\nk\nl\n"},
    {0x019D, "N\nn\n"},
    {0x01A0, "O\no\nOI\noi\nP\np\n"},
    {0x01AB, "t\nT\nt\nT\nU\nu\n"},
    {0x01B2, "V\nY\ny\nZ\nz\n"},
    {0x01C4, "DZ\nDz\ndz\nLJ\nLj\nlj\nNJ\nNj\nnj\nA\na\nI\ni\nO\no\nU\nu\nU\nu\nU\nu\nU\nu\nU\nu\n"},
    {0x01DE, "A\na\nA\na\nAE\nae\nG\ng\nG\ng\nK\nk\nO\no\nO\no\n"},
    {0x01F0, "j\nDZ\nDz\ndz\nG\ng\n"},
    {0x01F8, "N\nn\nA\na\nAE\nae\nO\no\nA\na\nA\na\nE\ne\nE\ne\nI\ni\nI\ni\nO\no\nO\no\nR\nr\nR\nr\nU\nu\nU\nu\nS\ns\n"
     "T\nt\n"},
    {0x021E, "H\nh\n"},
    {0x0221, "d\n"},
    {0x0224, "Z\nz\nA\na\nE\ne\nO\no\nO\no\nO\no\nO\no\nY\ny\nl\nn\nt\nj\ndb\nqp\nA\nC\nc\nL\nT\ns\nz\n"},
    {0x0243, "B\nU\n"},
    {0x0246, "E\ne\nJ\nj\n"},
    {0x024C, "R\nr\nY\ny\n"},
    {0x0253, "b\n"},
    {0x0255, "c\nd\nd\n"},
    {0x025B, "e\n"},
    {0x025F, "j\ng\ng\nG\n"},
    {0x0266, "h\nh\ni\n"},
    {0x026A, "I\nl\nl\nl\n"},
    {0x0271, "m\nn\nn\nN\n"},
    {0x0276, "OE\n"},
    {0x027C, "r\nr\nr\n"},
    {0x0280, "R\n"},
    {0x0282, "s\n"},
    {0x0288, "t\nu\n"},
    {0x028B, "v\n"},
    {0x028F, "Y\nz\nz\n"},
    {0x0299, "B\n"},
    {0x029B, "G\nH\nj\n"},
    {0x029F, "L\nq\n"},
    {0x02A3, "dz\n"},
    {0x02A5, "dz\nts\n"},
    {0x02AA, "ls\nlz\n"},
    {0x02B9, "'\n\"\n'\n'\n'\n"},
    {0x02C2, "<\n>\n^\n"},
    {0x02C6, "^\n"},
    {0x02C8, "'\n"},
    {0x02CB, "`\n"},
    {0x02D0, ":\n"},
    {0x02D6, "+\n-\n"},
    {0x02DC, "~\n"},
    {0x0374, "'\n"},
    {0x037A, "i\n"},
    {0x037E, ";\n"},
    {0x0386, "A\n"},
    {0x0388, "E\nE\nI\n"},
    {0x038C, "O\n"},
    {0x038E, "Y\nO\ni\nA\nB\nG\nD\nE\nZ\nE\nTH\nI\nK\nL\nM\nN\nX\nO\nP\nR\n"},
    {0x03A3, "S\nT\nY\nPH\nCH\nPS\nO\nI\nY\na\ne\ne\ni\ny\na\nb\ng\nd\ne\nz\ne\nth\ni\nk\nl\nm\nn\nx\no\np\nr\ns\ns\n"
     "t\ny\nph\nch\nps\no\ni\ny\no\ny\no\n"},
    {0x03D0, "b\nth\nY\nY\nY\nph\np\n"},
    {0x03F0, "k\nr\ns\nj\nTH\ne\n"},
    {0x03F7, "S\ns\nS\nS\ns\n"},
    {0x0400, "E\nE\nD\nG\nE\nZ\nI\nI\nJ\nL\nN\nC\nK\nI\nU\nD\nA\nB\nV\nG\nD\nE\nZ\nZ\nI\nJ\nK\nL\nM\nN\nO\nP\nR\nS\n"
     "T\nU\nF\nH\nC\nC\nS\nS\n"},
    {0x042B, "Y\n"},
    {0x042D, "E\nU\nA\na\nb\nv\ng\nd\ne\nz\nz\ni\nj\nk\nl\nm\nn\no\np\nr\ns\nt\nu\nf\nh\nc\nc\ns\ns\n\"\ny\n'\ne\nu\n"
     "a\ne\ne\nd\ng\ne\nz\ni\ni\nj\nl\nn\nc\nk\ni\nu\nd\n"},
    {0x0490, "G\ng\nG\ng\nG\ng\n"},
    {0x0498, "Z\nz\n"},
    {0x04C1, "Z\nz\n"},
    {0x04D0, "A\na\nA\na\nAE\nae\nE\ne\n"},
    {0x04DC, "Z\nz\nZ\nz\n"},
    {0x04E2, "I\ni\nI\ni\nO\no\n"},
    {0x04EC, "E\ne\nU\nu\nU\nu\nU\nu\nC\nc\n"},
    {0x04F8, "Y\ny\n"},
    {0x0531, "A\nB\nG\nD\nE\nZ\nE\n"},
    {0x0539, "T'\nZ\nI\nL\nX\nC\nK\nH\nJ\nG\nC\nM\nY\nN\nS\nO\nC'\nP\nJ\nR\nS\nV\nT\nR\nC'\nW\nP'\nK'\nO\nF\n"},
    {0x0561, "a\nb\ng\nd\ne\nz\ne\n"},
    {0x0569, "t'\nz\ni\nl\nx\nc\nk\nh\nj\ng\nc\nm\ny\nn\ns\no\nc'\np\nj\nr\ns\nv\nt\nr\nc'\nw\np'\nk'\no\nf\nev\n"},
    {0x05B0, "e\ne\na\no\ni\ne\ne\na\na\no\n"},
    {0x05BB, "u\n"},
    {0x05D0, "'\nb\ng\nd\nh\nw\nz\nh\nt\ny\nk\nk\nl\nm\nm\nn\nn\ns\n'\np\np\nz\nz\nq\nr\ns\nt\n"},
    {0x05F0, "ww\nwy\nyy\n"},
    {0x0622, "a\na\nw\na\ny\na\nb\nt\nt\nth\nj\nh\nkh\nd\ndh\nr\nz\ns\nsh\ns\nd\nt\nz\n"},
    {0x063A, "gh\n"},
    {0x0641, "f\nq\nk\nl\nm\nn\nh\nw\ny\ny\n"},
    {0x0660, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n%\n"},
    {0x067E, "p\n"},
    {0x0686, "ch\n"},
    {0x0698, "zh\n"},
    {0x06A4, "v\n"},
    {0x06A9, "k\n"},
    {0x06AD, "ng\n"},
    {0x06AF, "g\n"},
    {0x06CB, "v\ny\n"},
    {0x06F0, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n"},
    {0x070D, "*\n"},
    {0x0712, "b\ng\ng\nd\ndr\nh\nw\nz\nh\nt\nt\ny\nyh\nk\nl\nm\nn\ns\ns\n"},
    {0x0726, "p\np\ns\nq\nr\nsh\nt\n"},
    {0x0730, "a\na\na\no\no\na\ne\ne\ne\ne\ni\ni\nu\nu\nu\no\n"},
    {0x0742, "i\n"},
    {0x0780, "h\ns\nn\nr\nb\nl\nk\n'\nv\nm\nf\nd\nt\nl\ng\nn\ns\nd\nz\nt\ny\np\nj\nc\ntt\nh\nkh\ndh\n"},
    {0x079D, "s\ns\nd\nt\n"},
    {0x07A3, "g\nq\n"},
    {0x07A6, "a\na\ni\ni\nu\nu\ne\ne\no\no\n"},
    {0x0901, "\1am\n\1am\n\1ah\n"},
    {0x0905, "a\na\ni\ni\nu\nu\nr\nl\ne\ne\ne\nai\no\no\no\nau\nka\nkha\nga\ngha\nna\nca\ncha\nja\njha\nna\nta\ntha\n"
     "da\ndha\nna\nta\ntha\nda\ndha\nna\nna\npa\npha\nba\nbha\nma\nya\nra\nra\nla\nla\nla\nva\nsa\nsa\nsa\n"
     "ha\n"},
    {0x093E, "\1a\n\1i\n\1i\n\1u\n\1u\n\1r\n\1r\n\1e\n\1e\n\1e\n\1ai\n\1o\n\1o\n\1o\n\1au\n\1\n"},
    {0x0950, "'om\n\1a\n\1a\n\1a\n\1a\n"},
    {0x0958, "qa\nkha\nga\nza\nra\nrha\nfa\nya\nr\nl\n\1l\n\1l\n"},
    {0x0966, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n"},
    {0x0981, "\1am\n\1am\n\1ah\n"},
    {0x0985, "a\na\ni\ni\nu\nu\nr\nl\n"},
    {0x098F, "e\nai\n"},
    {0x0993, "o\nau\nka\nkha\nga\ngha\nna\nca\ncha\nja\njha\nna\nta\ntha\nda\ndha\nna\nta\ntha\nda\ndha\nna\n"},
    {0x09AA, "pa\npha\nba\nbha\nma\nya\nra\n"},
    {0x09B2, "la\n"},
    {0x09B6, "sa\nsa\nsa\nha\n"},
    {0x09BE, "\1a\n\1i\n\1i\n\1u\n\1u\n\1r\n\1r\n"},
    {0x09C7, "\1e\n\1ai\n"},
    {0x09CB, "\1o\n\1au\n\1\nt\n"},
    {0x09D7, "\1a\n"},
    {0x09DC, "ra\nrha\n"},
    {0x09DF, "ya\nr\nl\n\1l\n\1l\n"},
    {0x09E6, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\nra\nra\n"},
    {0x0A01, "\1am\n\1am\n"},
    {0x0A05, "a\na\ni\ni\nu\nu\n"},
    {0x0A0F, "e\nai\n"},
    {0x0A13, "o\nau\nka\nkha\nga\ngha\nna\nca\ncha\nja\njha\nna\nta\ntha\nda\ndha\nna\nta\ntha\nda\ndha\nna\n"},
    {0x0A2A, "pa\npha\nba\nbha\nma\nya\nra\n"},
    {0x0A32, "la\nla\n"},
    {0x0A35, "va\nsa\n"},
    {0x0A38, "sa\nha\n"},
    {0x0A3E, "\1a\n\1i\n\1i\n\1u\n\1u\n"},
    {0x0A47, "\1e\n\1ai\n"},
    {0x0A4B, "\1o\n\1au\n\1\n"},
    {0x0A59, "kha\nga\nza\nra\n"},
    {0x0A5E, "fa\n"},
    {0x0A66, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n\1a\n\1a\n"},
    {0x0A81, "\1am\n\1am\n\1ah\n"},
    {0x0A85, "a\na\ni\ni\nu\nu\nr\nl\ne\n"},
    {0x0A8F, "e\nai\no\n"},
    {0x0A93, "o\nau\nka\nkha\nga\ngha\nna\nca\ncha\nja\njha\nna\nta\ntha\nda\ndha\nna\nta\ntha\nda\ndha\nna\n"},
    {0x0AAA, "pa\npha\nba\nbha\nma\nya\nra\n"},
    {0x0AB2, "la\nla\n"},
    {0x0AB5, "va\nsa\nsa\nsa\nha\n"},
    {0x0ABE, "\1a\n\1i\n\1i\n\1u\n\1u\n\1r\n\1r\n\1e\n"},
    {0x0AC7, "\1e\n\1ai\n\1o\n"},
    {0x0ACB, "\1o\n\1au\n\1\n"},
    {0x0AD0, "'om\n"},
    {0x0AE0, "r\nl\n"},
    {0x0AE6, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n"},
    {0x0B01, "\1am\n\1am\n\1ah\n"},
    {0x0B05, "a\na\ni\ni\nu\nu\nr\nl\n"},
    {0x0B0F, "e\nai\n"},
    {0x0B13, "o\nau\nka\nkha\nga\ngha\nna\nca\ncha\nja\njha\nna\nta\ntha\nda\ndha\nna\nta\ntha\nda\ndha\nna\n"},
    {0x0B2A, "pa\npha\nba\nbha\nma\nya\nra\n"},
    {0x0B32, "la\nla\n"},
    {0x0B35, "va\nsa\nsa\nsa\nha\n"},
    {0x0B3E, "\1a\n\1i\n\1i\n\1u\n\1u\n\1r\n"},
    {0x0B47, "\1e\n\1ai\n"},
    {0x0B4B, "\1o\n\1au\n\1\n"},
    {0x0B56, "\1a\n\1a\n"},
    {0x0B5C, "ra\nrha\n"},
    {0x0B5F, "ya\nr\nl\n"},
    {0x0B66, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n"},
    {0x0B71, "wa\n"},
    {0x0B82, "\1am\nh\n"},
    {0x0B85, "a\na\ni\ni\nu\nu\n"},
    {0x0B8E, "e\ne\nai\n"},
    {0x0B92, "o\no\nau\nka\n"},
    {0x0B99, "na\nca\n"},
    {0x0B9C, "ja\n"},
    {0x0B9E, "na\nta\n"},
    {0x0BA3, "na\nta\n"},
    {0x0BA8, "na\nna\npa\n"},
    {0x0BAE, "ma\nya\nra\nra\nla\nla\nla\nva\nsa\nsa\nsa\nha\n"},
    {0x0BBE, "\1a\n\1i\n\1i\n\1u\n\1u\n"},
    {0x0BC6, "\1e\n\1e\n\1ai\n"},
    {0x0BCA, "\1o\n\1o\n\1au\n\1\n"},
    {0x0BD7, "\1a\n"},
    {0x0BE6, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n100\n1000\n"},
    {0x0C01, "\1am\n\1am\n\1ah\n"},
    {0x0C05, "a\na\ni\ni\nu\nu\nr\nl\n"},
    {0x0C0E, "e\ne\nai\n"},
    {0x0C12, "o\no\nau\nka\nkha\nga\ngha\nna\nca\ncha\nja\njha\nna\nta\ntha\nda\ndha\nna\nta\ntha\nda\ndha\nna\n"},
    {0x0C2A, "pa\npha\nba\nbha\nma\nya\nra\nra\nla\nla\n"},
    {0x0C35, "va\nsa\nsa\nsa\nha\n"},
    {0x0C3E, "\1a\n\1i\n\1i\n\1u\n\1u\n\1r\n\1r\n"},
    {0x0C46, "\1e\n\1e\n\1ai\n"},
    {0x0C4A, "\1o\n\1o\n\1au\n\1\n"},
    {0x0C55, "\1a\n\1a\n"},
    {0x0C60, "r\nl\n"},
    {0x0C66, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n"},
    {0x0C82, "\1am\n\1ah\n"},
    {0x0C85, "a\na\ni\ni\nu\nu\nr\nl\n"},
    {0x0C8E, "e\ne\nai\n"},
    {0x0C92, "o\no\nau\nka\nkha\nga\ngha\nna\nca\ncha\nja\njha\nna\nta\ntha\nda\ndha\nna\nta\ntha\nda\ndha\nna\n"},
    {0x0CAA, "pa\npha\nba\nbha\nma\nya\nra\nra\nla\nla\n"},
    {0x0CB5, "va\nsa\nsa\nsa\nha\n"},
    {0x0CBE, "\1a\n\1i\n\1i\n\1u\n\1u\n\1r\n\1r\n"},
    {0x0CC6, "\1e\n\1e\n\1ai\n"},
    {0x0CCA, "\1o\n\1o\n\1au\n\1\n"},
    {0x0CD5, "\1a\n\1a\n"},
    {0x0CDE, "la\n"},
    {0x0CE0, "r\nl\n"},
    {0x0CE6, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n"},
    {0x0D02, "\1am\n\1ah\n"},
    {0x0D05, "a\na\ni\ni\nu\nu\nr\nl\n"},
    {0x0D0E, "e\ne\nai\n"},
    {0x0D12, "o\no\nau\nka\nkha\nga\ngha\nna\nca\ncha\nja\njha\nna\nta\ntha\nda\ndha\nna\nta\ntha\nda\ndha\nna\n"},
    {0x0D2A, "pa\npha\nba\nbha\nma\nya\nra\nra\nla\nla\nla\nva\nsa\nsa\nsa\nha\n"},
    {0x0D3E, "\1a\n\1i\n\1i\n\1u\n\1u\n\1r\n"},
    {0x0D46, "\1e\n\1e\n\1ai\n"},
    {0x0D4A, "\1ea\n\1ea\n\1e\n\1\n"},
    {0x0D57, "\1a\n"},
    {0x0D60, "r\nl\n"},
    {0x0D66, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n"},
    {0x0E01, "k\nkh\nkh\nkh\nk'h\nkh\nng\nc\nch\nch\ns\nch\ny\nd\nt\nth\nth\nt'h\nn\nd\nt\nth\nth\nth\nn\nb\np\nph\n"
     "f\nph\nf\nph\nm\ny\nr\nv\nl\nl\nw\ns\ns'\ns\nh\nl\nx\nh\n"},
    {0x0E30, "a\na\na\na\ni\ni\nu\nu\nu\nu\n"},
    {0x0E40, "e\nae\no\ni\ni\ni\n<<\n"},
    {0x0E4E, "~\n"},
    {0x0E50, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n||\n>>\n"},
    {0x1000, "k\nhk\ng\ngh\nng\nhc\ns\nj\njh\nny\nny\nt\nht\nd\ndh\nn\nt\nht\nd\ndh\nn\np\nhp\nb\nbh\nm\ny\nr\nl\nw\n"
     "s\nh\nl\na\n"},
    {0x1023, "i\ni\nu\nu\ne\n"},
    {0x1029, "au\nau\nar\nar\ni\ne\nu\nuu\nay\nell\n"},
    {0x1036, "an\n"},
    {0x103B, "ya\nya\nw\nha\n"},
    {0x1040, "0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n,\n.\n"},
    {0x104F, "eat\n"},
    {0x10D0, "a\nb\ng\nd\ne\nv\nz\nt\ni\nk'\nl\nm\nn\no\np'\nzh\nr\ns\nt'\nu\np\nk\ngh\nq'\nsh\nch\nts\ndz\nts'\nch'\n"
     "kh\nj\nh\n"},
    {0x10F3, "ui\nq\n"},
    {0x1100, "g\nkk\nn\nd\ntt\nl\nm\nb\npp\ns\nss\n"},
    {0x110C, "j\njj\nch\nk\nt\np\nh\n"},
    {0x1161, "a\nae\nya\nyae\neo\ne\nyeo\nye\no\nwa\nwae\noe\nyo\nu\nwo\nwe\nwi\nyu\neu\nui\ni\n"},
    {0x11A8, "g\nkk\ngs\nn\nnj\nnh\nd\nl\nlg\nlm\nlb\nls\nlt\nlp\nlh\nm\nb\nbs\ns\nss\nng\nj\nch\nk\nt\np\nh\n"},
    {0x1200, "ha\nhu\nhi\nha\nhe\nh\nho\n"},
    {0x1208, "la\nlu\nli\nla\nle\nl\nlo\n"},
    {0x1210, "ha\nhu\nhi\nha\nhe\nh\nho\n"},
    {0x1218, "ma\nmu\nmi\nma\nme\nm\nmo\n"},
    {0x1220, "sa\nsu\nsi\nsa\nse\ns\nso\n"},
    {0x1228, "ra\nru\nri\nra\nre\nr\nro\n"},
    {0x1230, "sa\nsu\nsi\nsa\nse\ns\nso\n"},
    {0x1238, "sa\nsu\nsi\nsa\nse\ns\nso\n"},
    {0x1240, "qa\nqu\nqi\nqa\nqe\nq\nqo\n"},
    {0x1250, "qa\nqu\nqi\nqa\nqe\nq\nqo\n"},
    {0x1260, "ba\nbu\nbi\nba\nbe\nb\nbo\n"},
    {0x1268, "va\nvu\nvi\nva\nve\nv\nvo\n"},
    {0x1270, "ta\ntu\nti\nta\nte\nt\nto\n"},
    {0x1278, "ca\ncu\nci\nca\nce\nc\nco\n"},
    {0x1280, "ha\nhu\nhi\nha\nhe\nh\nho\n"},
    {0x1290, "na\nnu\nni\nna\nne\nn\nno\n"},
    {0x1298, "na\nnu\nni\nna\nne\nn\nno\n"},
    {0x12A0, "a\nu\ni\na\ne\n"},
    {0x12A6, "o\na\nka\nku\nki\nka\nke\nk\nko\n"},
    {0x12B8, "ka\nku\nki\nka\nke\nk\nko\n"},
    {0x12C8, "wa\nwu\nwi\nwa\nwe\nw\nwo\n"},
    {0x12D8, "za\nzu\nzi\nza\nze\nz\nzo\n"},
    {0x12E0, "za\nzu\nzi\nza\nze\nz\nzo\n"},
    {0x12E8, "ya\nyu\nyi\nya\nye\ny\nyo\n"},
    {0x12F0, "da\ndu\ndi\nda\nde\nd\ndo\n"},
    {0x1300, "ga\ngu\ngi\nga\nge\ng\ngo\n"},
    {0x1308, "ga\ngu\ngi\nga\nge\ng\ngo\n"},
    {0x1318, "na\nnu\nni\nna\nne\nn\nno\n"},
    {0x1320, "ta\ntu\nti\nta\nte\nt\nto\n"},
    {0x1328, "ca\ncu\nci\nca\nce\nc\nco\n"},
    {0x1330, "pa\npu\npi\npa\npe\np\npo\n"},
    {0x1338, "sa\nsu\nsi\nsa\nse\ns\nso\n"},
    {0x1340, "da\ndu\ndi\nda\nde\nd\ndo\n"},
    {0x1348, "fa\nfu\nfi\nfa\nfe\nf\nfo\n"},
    {0x1350, "pa\npu\npi\npa\npe\np\npo\n"},
    {0x1358, "rya\nmya\nfya\n"},
    {0x1361, " : \n.\n,\n;\n,\n:-\n"},
    {0x1369, "1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n20\n30\n40\n50\n60\n70\n80\n90\n100\n10,000\n"},
    {0x1D00, "A\nAE\n"},
    {0x1D03, "B\nC\nD\nD\nE\n"},
    {0x1D0A, "J\nK\nL\nM\n"},
    {0x1D0F, "O\n"},
    {0x1D18, "P\n"},
    {0x1D1B, "T\nU\n"},
    {0x1D20, "V\nW\nZ\n"},
    {0x1D6B, "ue\nb\nd\nf\nm\nn\np\nr\nr\ns\nt\nz\n"},
    {0x1D7A, "th\nI\n"},
    {0x1D7D, "p\nU\n"},
    {0x1D80, "b\nd\nf\ng\nk\nl\nm\nn\np\nr\ns\n"},
    {0x1D8C, "v\nx\nz\na\n"},
    {0x1D91, "d\ne\ne\n"},
    {0x1D96, "i\n"},
    {0x1D99, "u\n"},
    {0x1E00, "A\na\nB\nb\nB\nb\nB\nb\nC\nc\nD\nd\nD\nd\nD\nd\nD\nd\nD\nd\nE\ne\nE\ne\nE\ne\nE\ne\nE\ne\nF\nf\nG\ng\n"
     "H\nh\nH\nh\nH\nh\nH\nh\nH\nh\nI\ni\nI\ni\nK\nk\nK\nk\nK\nk\nL\nl\nL\nl\nL\nl\nL\nl\nM\nm\nM\nm\nM\nm\n"
     "N\nn\nN\nn\nN\nn\nN\nn\nO\no\nO\no\nO\no\nO\no\nP\np\nP\np\nR\nr\nR\nr\nR\nr\nR\nr\nS\ns\nS\ns\nS\ns\n"
     "S\ns\nS\ns\nT\nt\nT\nt\nT\nt\nT\nt\nU\nu\nU\nu\nU\nu\nU\nu\nU\nu\nV\nv\nV\nv\nW\nw\nW\nw\nW\nw\nW\nw\n"
     "W\nw\nX\nx\nX\nx\nY\ny\nZ\nz\nZ\nz\nZ\nz\nh\nt\nw\ny\na\ns\ns\ns\nSS\n"},
    {0x1EA0, "A\na\nA\na\nA\na\nA\na\nA\na\nA\na\nA\na\nA\na\nA\na\nA\na\nA\na\nA\na\nE\ne\nE\ne\nE\ne\nE\ne\nE\ne\n"
     "E\ne\nE\ne\nE\ne\nI\ni\nI\ni\nO\no\nO\no\nO\no\nO\no\nO\no\nO\no\nO\no\nO\no\nO\no\nO\no\nO\no\nO\no\n"
     "U\nu\nU\nu\nU\nu\nU\nu\nU\nu\nU\nu\nU\nu\nY\ny\nY\ny\nY\ny\nY\ny\nLL\nll\nV\nv\nY\ny\na\nha\na\nha\na\n"
     "ha\na\nha\nA\nHA\nA\nHA\nA\nHA\nA\nHA\ne\nhe\ne\nhe\ne\nhe\n"},
    {0x1F18, "E\nHE\nE\nHE\nE\nHE\n"},
    {0x1F20, "e\nhe\ne\nhe\ne\nhe\ne\nhe\nE\nHE\nE\nHE\nE\nHE\nE\nHE\ni\nhi\ni\nhi\ni\nhi\ni\nhi\nI\nHI\nI\nHI\nI\n"
     "HI\nI\nHI\no\nho\no\nho\no\nho\n"},
    {0x1F48, "O\nHO\nO\nHO\nO\nHO\n"},
    {0x1F50, "y\nhy\ny\nhy\ny\nhy\ny\nhy\n"},
    {0x1F59, "HY\n"},
    {0x1F5B, "HY\n"},
    {0x1F5D, "HY\n"},
    {0x1F5F, "HY\no\nho\no\nho\no\nho\no\nho\nO\nHO\nO\nHO\nO\nHO\nO\nHO\na\na\ne\ne\ne\ne\ni\ni\no\no\ny\ny\no\no\n"},
    {0x1F80, "ai\nhai\nai\nhai\nai\nhai\nai\nhai\nAI\nHAI\nAI\nHAI\nAI\nHAI\nAI\nHAI\nei\nhei\nei\nhei\nei\nhei\nei\n"
     "hei\nEI\nHEI\nEI\nHEI\nEI\nHEI\nEI\nHEI\noi\nhoi\noi\nhoi\noi\nhoi\noi\nhoi\nOI\nHOI\nOI\nHOI\nOI\nHOI\n"
     "OI\nHOI\na\na\nai\nai\nai\n"},
    {0x1FB6, "a\nai\nA\nA\nA\nA\nAI\n"},
    {0x1FBE, "i\n"},
    {0x1FC2, "ei\nei\nei\n"},
    {0x1FC6, "e\nei\nE\nE\nE\nE\nEI\n"},
    {0x1FD0, "i\ni\ni\ni\n"},
    {0x1FD6, "i\ni\nI\nI\nI\nI\n"},
    {0x1FE0, "y\ny\ny\ny\nr\nrh\ny\ny\nY\nY\nY\nY\nRH\n"},
    {0x1FF2, "oi\noi\noi\n"},
    {0x1FF6, "o\noi\nO\nO\nO\nO\nOI\n"},
    {0x2000, " \n \n \n \n \n \n \n \n \n \n \n"},
    {0x2010, "-\n-\n-\n-\n-\n-\n||\n"},
    {0x2018, "'\n'\n,\n'\n\"\n\"\n,,\n\"\n"},
    {0x2024, ".\n..\n...\n"},
    {0x2032, "'\n\"\n"},
    {0x2039, "<\n>\n"},
    {0x203C, "!!\n"},
    {0x2044, "/\n[\n]\n\?\?\n\?!\n!\?\n"},
    {0x204E, "*\n"},
    {0x205F, " \n"},
    {0x20A0, "CE\n"},
    {0x20A2, "Cr\nFr.\nL.\n"},
    {0x20A7, "Pts\n"},
    {0x20B9, "Rs\nTL\n"},
    {0x2100, "a/c\na/s\nC\n"},
    {0x2105, "c/o\nc/u\n"},
    {0x210A, "g\nH\nx\nH\nh\n"},
    {0x2110, "I\nI\nL\nl\n"},
    {0x2115, "N\nNo\n(P)\nP\nP\nQ\nR\nR\nR\nRx\n"},
    {0x2121, "TEL\n"},
    {0x2124, "Z\n"},
    {0x2126, "O\n"},
    {0x2128, "Z\n"},
    {0x212A, "K\nA\nB\nC\n"},
    {0x212F, "e\nE\nF\n"},
    {0x2133, "M\no\n"},
    {0x2139, "i\n"},
    {0x213B, "FAX\n"},
    {0x2145, "D\nd\ne\ni\nj\n"},
    {0x2150, " 1/7\n 1/9\n 1/10\n 1/3\n 2/3\n 1/5\n 2/5\n 3/5\n 4/5\n 1/6\n 5/6\n 1/8\n 3/8\n 5/8\n 7/8\n 1/\nI\nII\n"
     "III\nIV\nV\nVI\nVII\nVIII\nIX\nX\nXI\nXII\nL\nC\nD\nM\ni\nii\niii\niv\nv\nvi\nvii\nviii\nix\nx\nxi\n"
     "xii\nl\nc\nd\nm\n"},
    {0x2189, " 0/3\n"},
    {0x2190, "<-\n"},
    {0x2192, "->\n"},
    {0x2194, "<->\n"},
    {0x2212, "-\n"},
    {0x2215, "/\n\\\n"},
    {0x2223, "|\n"},
    {0x2225, "||\n"},
    {0x226A, "<<\n>>\n"},
    {0x2329, "<\n>\n"},
    {0x2474, "(1)\n(2)\n(3)\n(4)\n(5)\n(6)\n(7)\n(8)\n(9)\n(10)\n(11)\n(12)\n(13)\n(14)\n(15)\n(16)\n(17)\n(18)\n"
     "(19)\n(20)\n1.\n2.\n3.\n4.\n5.\n6.\n7.\n8.\n9.\n10.\n11.\n12.\n13.\n14.\n15.\n16.\n17.\n18.\n19.\n20.\n"
     "(a)\n(b)\n(c)\n(d)\n(e)\n(f)\n(g)\n(h)\n(i)\n(j)\n(k)\n(l)\n(m)\n(n)\n(o)\n(p)\n(q)\n(r)\n(s)\n(t)\n"
     "(u)\n(v)\n(w)\n(x)\n(y)\n(z)\n"},
    {0x2985, "((\n))\n"},
    {0x2A74, "::=\n==\n===\n"},
    {0x2C60, "L\nl\nL\nP\nR\na\nt\nH\nh\nK\nk\nZ\nz\n"},
    {0x2C6E, "M\n"},
    {0x2C71, "v\nW\nw\nv\n"},
    {0x2C78, "e\n"},
    {0x2C7A, "o\n"},
    {0x2C7E, "S\nZ\n"},
    {0x2E80, "you\nchang\nya\nyin\nya\nren\njiong\n"},
    {0x2E88, "dao\ndao\nbo\njie\nxiao\nxiao\nwu\nwang\nwang\nwu\nsi\nyao\nji\nji\nxin\nxin\nshou\npu\n"},
    {0x2E9B, "ri\nri\nyue\ndai\nmu\nmin\nshui\nshui\nbiao\nzhao\nzhao\nqiang\nniu\nquan\n"},
    {0x2EAB, "mu\nshi\nshi\nshi\nsi\nsi\ngang\nwang\n"},
    {0x2EB4, "wang\n"},
    {0x2EB6, "ren\nren\n"},
    {0x2EB9, "lao\nyu\nyu\nrou\nju\ncao\ncao\ncao\nhu\nyi\nxi\nxi\njian\n"},
    {0x2EC8, "yan\nbei\n"},
    {0x2ECB, "che\nchuo\nchuo\nchuo\nfu\njin\nchang\nchang\nzhang\nmen\n"},
    {0x2ED6, "fu\nyu\nqing\nwei\nye\nfeng\nfei\nshi\n"},
    {0x2EDF, "shi\nshi\n"},
    {0x2EE2, "ma\ngu\ngui\nyu\nniao\nlu\nmai\nhuang\nmian\nqi\nqi\nchi\nchi\nlong\nlong\ngui\ngui\ngui\n"},
    {0x2F00, "yi\ngun\nzhu\npie\nyi\njue\ner\ntou\nren\ner\nru\nba\njiong\nmi\nbing\nji\nqian\ndao\nli\nbao\nbi\n"
     "fang\nxi\nshi\nbo\njie\nchang\nsi\nyou\nkou\nwei\ntu\nshi\nzhi\nsui\nxi\nda\nnu\nzi\nmian\ncun\nxiao\n"
     "you\nshi\nche\nshan\nchuan\ngong\nji\njin\ngan\nyao\nguang\nyin\ngong\nyi\ngong\nji\nshan\nchi\nxin\n"
     "ge\nhu\nshou\nzhi\npu\nwen\ndou\njin\nfang\nwu\nri\nyue\nyue\nmu\nqian\nzhi\ndai\nshu\nwu\nbi\nmao\n"
     "shi\nqi\nshui\nhuo\nzhao\nfu\nyao\npan\npian\nya\nniu\nquan\nxuan\nyu\ngua\nwa\ngan\nsheng\nyong\ntian\n"
     "pi\nne\nbo\nbai\npi\nmin\nmu\nmao\nshi\nshi\nshi\nrou\nhe\nxue\nli\nzhu\nmi\nmi\nfou\nwang\nyang\nyu\n"
     "lao\ner\nlei\ner\nyu\nrou\nchen\nzi\nzhi\njiu\nshe\nchuan\nzhou\ngen\nse\ncao\nhu\nchong\nxue\nxing\n"
     "yi\nya\njian\njiao\nyan\ngu\ndou\nshi\nzhi\nbei\nchi\nzou\nzu\nshen\nche\nxin\nchen\nchuo\nyi\nyou\n"
     "bian\nli\njin\nzhang\nmen\nfu\nli\nzhui\nyu\nqing\nfei\nmian\nge\nwei\njiu\nyin\nye\nfeng\nfei\nshi\n"
     "shou\nxiang\nma\ngu\ngao\nbiao\ndou\nchang\nge\ngui\nyu\nniao\nlu\nlu\nmai\nma\nhuang\nshu\nhei\nzhi\n"
     "mian\nding\ngu\nshu\nbi\nqi\nchi\nlong\ngui\nyue\n"},
    {0x3001, ",\n.\n"},
    {0x3007, "ling\n<\n>\n<<\n>>\n"},
    {0x3014, "[\n]\n"},
    {0x3018, "[\n]\n[\n]\n"},
    {0x301D, "\"\n\"\n"},
    {0x3038, "shi\nnian\nsa\n"},
    {0x3041, "~a\na\n~i\ni\n~u\nu\n~e\ne\n~o\no\nka\nga\nki\ngi\nku\ngu\nke\nge\nko\ngo\nsa\nza\nshi\nji\nsu\nzu\nse\n"
     "ze\nso\nzo\nta\nda\nchi\ndji\n~tsu\ntsu\ndzu\nte\nde\nto\ndo\nna\nni\nnu\nne\nno\nha\nba\npa\nhi\nbi\n"
     "pi\nfu\nbu\npu\nhe\nbe\npe\nho\nbo\npo\nma\nmi\nmu\nme\nmo\n~ya\nya\n~yu\nyu\n~yo\nyo\nra\nri\nru\nre\n"
     "ro\n~wa\nwa\nwi\nwe\nwo\nn\nvu\n"},
    {0x30A1, "~a\na\n~i\ni\n~u\nu\n~e\ne\n~o\no\nka\nga\nki\ngi\nku\ngu\nke\nge\nko\ngo\nsa\nza\nshi\nji\nsu\nzu\nse\n"
     "ze\nso\nzo\nta\nda\nchi\ndji\n~tsu\ntsu\ndzu\nte\nde\nto\ndo\nna\nni\nnu\nne\nno\nha\nba\npa\nhi\nbi\n"
     "pi\nfu\nbu\npu\nhe\nbe\npe\nho\nbo\npo\nma\nmi\nmu\nme\nmo\n~ya\nya\n~yu\nyu\n~yo\nyo\nra\nri\nru\nre\n"
     "ro\n~wa\nwa\nwi\nwe\nwo\nn\nvu\n~ka\n~ke\nva\nvi\nve\nvo\n"},
    {0x3105, "b\np\nm1\nf\nd\nt\nn1\nl\ng\nk\nh\nj\nq\nx\nzhi1\nchi1\nshi1\nri1\nzi1\nci1\nsi1\na1\no1\ne1\neh1\nai1\n"
     "ei1\nao1\nou1\nan1\nen1\nang1\neng1\ner1\nyi1\nwu1\nyu1\n"},
    {0x3131, "g\nkk\ngs\nn\nnj\nnh\nd\ntt\nl\nlg\nlm\nlb\nls\nlt\nlp\n"},
    {0x3141, "m\nb\npp\n"},
    {0x3145, "s\nss\n"},
    {0x3148, "j\njj\nch\nk\nt\np\nh\na\nae\nya\nyae\neo\ne\nyeo\nye\no\nwa\nwae\noe\nyo\nu\nwo\nwe\nwi\nyu\neu\nui\n"
     "i\n"},
    {0x3200, "(g)\n(n)\n(d)\n(l)\n(m)\n(b)\n(s)\n()\n(j)\n(ch)\n(k)\n(t)\n(p)\n(h)\n(ga)\n(na)\n(da)\n(la)\n(ma)\n"
     "(ba)\n(sa)\n(a)\n(ja)\n(cha)\n(ka)\n(ta)\n(pa)\n(ha)\n(ju)\n"},
    {0x3260, "g\nn\nd\nl\nm\nb\ns\n"},
    {0x3268, "j\nch\nk\nt\np\nh\nga\nna\nda\nla\nma\nba\nsa\na\nja\ncha\nka\nta\npa\nha\n"},
    {0x3371, "hPa\nda\nAU\nbar\noV\npc\ndm\n"},
    {0x337A, "IU\n"},
    {0x3380, "pA\nnA\n"},
    {0x3383, "mA\nkA\nKB\nMB\nGB\ncal\nkcal\npF\nnF\n"},
    {0x338E, "mg\nkg\nHz\nkHz\nMHz\nGHz\nTHz\n"},
    {0x3399, "fm\nnm\n"},
    {0x339C, "mm\ncm\nkm\n"},
    {0x33A7, "m/s\n"},
    {0x33A9, "Pa\nkPa\nMPa\nGPa\nrad\nrad/s\n"},
    {0x33B0, "ps\nns\n"},
    {0x33B3, "ms\npV\nnV\n"},
    {0x33B7, "mV\nkV\nMV\npW\nnW\n"},
    {0x33BD, "mW\nkW\nMW\n"},
    {0x33C2, "a.m.\nBq\ncc\ncd\nC/kg\nCo.\ndB\nGy\nha\nHP\nin\nKK\nKM\nkt\nlm\nln\nlog\nlx\nmb\nmil\nmol\npH\np.m.\n"
     "PPM\nPR\nsr\nSv\nWb\nV/m\nA/m\n"},
    {0x3400, "qiu\ntian\n"},
    {0x3404, "kua\nwu\nyin\n"},
    {0x340C, "yi\n"},
    {0x3416, "xie\n"},
    {0x341C, "chou\n"},
    {0x3421, "nuo\n"},
    {0x3424, "dan\n"},
    {0x3428, "xu\nxing\n"},
    {0x342B, "xiong\nliu\nlin\nxiang\nyong\nxin\nzhen\ndai\nwu\npan\nru\n"},
    {0x3437, "ma\nqian\nyi\nyin\nnei\ncheng\nfeng\n"},
    {0x3441, "zhuo\nfang\nao\nwu\nzuo\n"},
    {0x3447, "zhou\ndong\nsu\nyi\nqiong\nkuang\nlei\nnao\nzhu\nshu\n"},
    {0x3454, "xu\n"},
    {0x3457, "shen\njie\ndie\nnuo\nsu\nyi\nlong\nying\nbeng\n"},
    {0x3463, "lan\nmiao\nyi\nli\nji\nyu\nluo\nchai\n"},
    {0x346E, "hun\nxu\nhui\nrao\n"},
    {0x3473, "zhou\n"},
    {0x3475, "han\nxi\ntai\nyao\nhui\njun\nma\nlue\ntang\nyao\nzhao\nzhai\nyu\nzhuo\ner\nran\nqi\nchi\nwu\nhan\ntang\n"
     "se\nsi\nqiong\nlei\nsa\n"},
    {0x3491, "kui\npu\nta\nshu\nyang\nou\ntai\n"},
    {0x3499, "mian\nyin\ndiao\nyu\nmie\njun\nniao\nxie\nyou\n"},
    {0x34A4, "che\nfeng\nlei\nli\n"},
    {0x34A9, "luo\n"},
    {0x34AB, "ji\n"},
    {0x34B0, "quan\n"},
    {0x34B2, "cai\nliang\ngu\nmao\n"},
    {0x34B7, "gua\nsui\n"},
    {0x34BB, "mao\nman\nquan\nshi\nli\n"},
    {0x34C1, "wang\nkou\ndu\nzhen\nting\n"},
    {0x34C8, "bing\nhuo\ndong\ngong\ncheng\n"},
    {0x34CE, "qin\njiong\nlu\nxing\n"},
    {0x34D3, "nan\nxie\n"},
    {0x34D6, "bi\njie\nsu\n"},
    {0x34DA, "gong\n"},
    {0x34DC, "you\nxing\nqia\npi\ndian\nfu\nluo\nqia\nqia\ntang\nbai\ngan\nci\nxuan\nlang\n"},
    {0x34ED, "she\ndiao\nli\nhua\ntou\npian\ndi\nruan\ne\nqie\nyi\nzhuo\nrui\njian\n"},
    {0x34FC, "chi\nchong\nxi\n"},
    {0x3500, "lue\ndeng\nlin\njue\nsu\nxiao\nzan\n"},
    {0x3509, "zhu\nzhan\njian\nzou\nchua\nxie\nli\n"},
    {0x3511, "chi\nxi\njian\n"},
    {0x3515, "ji\n"},
    {0x3517, "fei\nchu\nbeng\njie\n"},
    {0x351C, "ba\nliang\nkuai\n"},
    {0x3520, "xia\nbie\njue\nlei\nxin\nbai\nyang\nlu\nbei\ne\nlu\n"},
    {0x352D, "che\nnuo\nxuan\nheng\nyu\n"},
    {0x3533, "gui\nyi\nxuan\ngong\nlou\nti\nle\nshi\n"},
    {0x353C, "sun\nyao\nxian\nzou\n"},
    {0x3541, "que\nyin\nxi\nzhi\njia\nhu\nla\nyi\nke\nfu\nqin\nai\n"},
    {0x354E, "ke\nchu\nxie\nchu\nwei\n"},
    {0x3555, "huan\nsu\nyou\n"},
    {0x3559, "jun\nzhao\nxu\nshi\n"},
    {0x355E, "shua\nkui\nshuang\nhe\ngai\nyan\nqiu\nshen\nhua\nxi\nfan\npang\ndan\nfang\ngong\nao\nfu\nne\nxue\nyou\n"
     "hua\n"},
    {0x3574, "chen\nguo\nn\nhua\nli\nfa\nxiao\npou\n"},
    {0x357D, "si\n"},
    {0x3580, "le\nlin\nyi\nhou\n"},
    {0x3585, "xu\nqu\ner\n"},
    {0x358A, "xun\n"},
    {0x358F, "nie\nwei\nxie\nti\nhong\ntun\nnie\nnie\nyin\nzhen\n"},
    {0x359E, "wai\nshou\nnuo\nye\nqi\ntou\nhan\njun\ndong\nhun\nlu\nju\nhuo\nling\n"},
    {0x35AD, "tian\nlun\n"},
    {0x35B5, "ge\nyan\nshi\nxue\npen\nchun\nniu\nduo\nze\ne\nxie\nyou\ne\nsheng\nwen\nku\nhu\nge\nxia\nman\nlue\nji\n"
     "hou\nzhi\n"},
    {0x35CF, "wai\n"},
    {0x35D1, "bai\nai\nzhui\nqian\ngou\ndan\nbei\nbo\nchu\nli\nxiao\nxiu\n"},
    {0x35E2, "hong\nti\ncu\nkuo\nlao\nzhi\nxie\nxi\n"},
    {0x35EB, "qie\nzha\nxi\n"},
    {0x35F0, "cong\nji\nhuo\nta\nyan\nxu\npo\nsai\n"},
    {0x35FB, "guo\nye\nxiang\nxue\nhe\nzuo\nyi\nci\n"},
    {0x3604, "leng\nxian\ntai\nrong\nyi\nzhi\nxi\nxian\nju\nji\nhan\n"},
    {0x3610, "pao\nli\n"},
    {0x3613, "lan\nsai\nhan\nyan\nqu\n"},
    {0x3619, "yan\nhan\nkan\nchi\nnie\nhuo\n"},
    {0x3620, "bi\nxia\nweng\nxuan\nwan\nyou\nqin\nxu\nnie\nbi\nhao\njing\nao\nao\n"},
    {0x3630, "zhen\ntan\nju\n"},
    {0x3634, "zuo\nbu\njie\nai\nzang\nci\nfa\n"},
    {0x363F, "nie\nliu\nmei\ndui\nbang\nbi\nbao\n"},
    {0x3647, "chu\nxia\ntian\nchang\n"},
    {0x364D, "duo\nwei\nfu\nduo\nyu\nye\nkui\nwei\nkuai\n"},
    {0x3657, "wei\nyao\nlong\nxing\nbu\nchi\nxie\nnie\nlang\nyi\nzong\nman\nzhang\nxia\ngun\nxie\n"},
    {0x3668, "ji\nliao\nyi\nji\nyin\n"},
    {0x366E, "da\nyi\nxie\nhao\nyong\nkan\nchan\ntai\ntang\nzhi\nbao\nmeng\nkui\nchan\nlei\n"},
    {0x367E, "xi\n"},
    {0x3680, "xi\nqiao\nnang\nyun\n"},
    {0x3685, "long\nfu\nzong\n"},
    {0x3689, "gu\nkai\ndiao\nhua\nkui\n"},
    {0x368F, "gao\ntao\n"},
    {0x3692, "shan\nlai\nnie\nfu\ngao\nqie\nban\njia\nkong\nxi\nyu\nzhui\nshen\nchuo\nxiao\nji\nnu\nxiao\nyi\nyu\nyi\n"
     "yan\nshen\nran\nhao\nsa\njun\nyou\n"},
    {0x36AF, "xin\npei\nqiu\nchan\n"},
    {0x36B4, "bu\ndong\nsi\ner\n"},
    {0x36B9, "mao\nyun\nji\n"},
    {0x36BD, "qiao\nxiong\npao\nchu\npeng\nnuo\njie\nyi\ner\nduo\n"},
    {0x36CA, "duo\n"},
    {0x36CD, "qie\nlu\nqiu\nsou\ncan\ndou\nxi\nfeng\nyi\nsuo\nqie\npo\nxin\ntong\nxin\nyou\nbei\nlong\n"},
    {0x36E3, "yun\nli\nta\nlan\nman\nqiang\nzhou\nyan\nxi\nlu\nxi\nsao\nfan\n"},
    {0x36F1, "wei\nfa\nyi\nnao\ncheng\ntan\nji\nshu\npian\nan\nkua\ncha\n"},
    {0x36FE, "xian\nzhi\n"},
    {0x3702, "feng\nlian\nxun\nxu\nmi\nhui\nmu\nyong\nzhan\nyi\nnou\ntang\nxi\nyun\nshu\nfu\nyi\nda\n"},
    {0x3715, "lian\ncao\ncan\nju\nlu\nsu\nnen\nao\nan\nqian\n"},
    {0x3720, "cui\ncong\n"},
    {0x3723, "ran\nnian\nmai\nxin\nyue\nnai\nao\nshen\nma\n"},
    {0x372E, "lan\nxi\nyue\nzhi\nweng\nhuai\nmeng\nniao\nwan\nmi\nnie\nqu\nzan\nlian\nzhi\nzi\nhai\nxu\nhao\nxuan\n"
     "zhi\nmian\nchun\ngou\n"},
    {0x3747, "chun\nluan\nzhu\nshou\nliao\njiu\nxie\nding\njie\nrong\nmang\n"},
    {0x3753, "ke\nyao\nning\nyi\nlang\nyong\nyin\nyan\nsu\n"},
    {0x375D, "lin\nya\nmao\nming\nzui\nyu\nyi\ngou\nmi\njun\nwen\n"},
    {0x3769, "kang\ndian\nlong\n"},
    {0x376D, "xing\ncui\nqiao\nmian\nmeng\nqin\n"},
    {0x3774, "wan\nde\nai\n"},
    {0x3778, "bian\nnou\nlian\njin\nyu\nchui\nzuo\nbo\nhui\nyao\ntui\nji\nan\nluo\nji\nwei\nbo\nza\nxu\nnian\nyun\n"},
    {0x378E, "ba\nzhe\nju\nwei\nxie\nqi\nyi\nxie\nci\nqiu\ndu\nniao\nqi\nji\ntui\n"},
    {0x379E, "song\ndian\nlao\nzhan\n"},
    {0x37A4, "yin\ncen\nji\nhui\nzi\nlan\nnao\nju\nqin\ndai\n"},
    {0x37AF, "jie\nxu\ncong\nyong\ndou\nchi\n"},
    {0x37B6, "min\nhuang\nsui\nke\nzu\nhao\ncheng\nxue\nni\nchi\nlian\nan\nmu\nsi\nxiang\nyang\nhua\ncuo\nqiu\nlao\n"
     "fu\ndui\nmang\nlang\ntuo\nhan\nmang\nbo\nqun\nqi\nhan\n"},
    {0x37D6, "long\nbin\ntiao\nze\nqi\nzan\nmi\npei\nzhan\nxiang\ngang\n"},
    {0x37E2, "qi\n"},
    {0x37E4, "lu\ncen\nyun\ne\nduan\nmin\nwei\nquan\nsou\nmin\ntu\n"},
    {0x37F0, "ming\nyao\njue\nli\nkuai\ngang\nyuan\nda\n"},
    {0x37F9, "lao\nlou\nqian\nao\nbiao\nyong\nmang\ndao\n"},
    {0x3802, "ao\n"},
    {0x3804, "xi\nfu\ndan\njiu\nrun\ntong\nqu\ne\nqi\nji\nji\nhua\njiao\nzui\nbiao\nmeng\nbai\nwei\nyi\nao\nyu\nhao\n"
     "dui\nwo\nni\ncuan\n"},
    {0x381F, "li\nlu\nniao\nhuai\nli\n"},
    {0x3825, "lu\nfeng\nmi\nyu\n"},
    {0x382A, "ju\n"},
    {0x382D, "zhan\npeng\nyi\n"},
    {0x3831, "ji\nbi\n"},
    {0x3834, "ren\nhuang\nfan\nge\nku\njie\nsha\n"},
    {0x383C, "si\ntong\nyuan\nzi\nbi\nkua\nli\nhuang\nxun\nnuo\n"},
    {0x3847, "zhe\nwen\nxian\nqia\nye\nmao\n"},
    {0x384E, "shan\nshu\n"},
    {0x3851, "qiao\nzhun\nkun\nwu\nying\nchuang\nti\nlian\nbi\ngou\nmang\nxie\nfeng\nlou\nzao\nzheng\nchu\nman\nlong\n"},
    {0x3865, "yin\npin\nzheng\njian\nluan\nnie\nyi\n"},
    {0x386D, "ji\nji\nzhai\nyu\njiu\nhuan\nzhi\nla\nling\nzhi\nben\nzha\nju\ndan\nliao\nyi\nzhao\nxian\nchi\nci\nchi\n"
     "yan\nlang\ndou\nlong\nchan\n"},
    {0x3888, "tui\ncha\nai\nchi\n"},
    {0x388D, "ying\nzhe\ntou\n"},
    {0x3891, "tui\ncha\nyao\nzong\n"},
    {0x3896, "pan\nqiao\nlian\nqin\nlu\nyan\nkang\nsu\nyi\nchan\njiong\njiang\n"},
    {0x38A3, "jing\n"},
    {0x38A5, "dong\n"},
    {0x38A7, "juan\nhan\ndi\n"},
    {0x38AC, "hong\n"},
    {0x38AE, "chi\ndiao\nbi\n"},
    {0x38B2, "xun\nlu\n"},
    {0x38B5, "xie\nbi\n"},
    {0x38B8, "bi\n"},
    {0x38BA, "xian\nrui\nbie\ner\njuan\n"},
    {0x38C0, "zhen\nbei\ne\nyu\nqu\nzan\nmi\nyi\nsi\n"},
    {0x38CC, "shan\ntai\nmu\njing\nbian\nrong\nceng\ncan\nding\n"},
    {0x38D9, "di\ntong\nta\nxing\nsong\nduo\nxi\ntao\n"},
    {0x38E2, "ti\nshan\njian\nzhi\nwei\nyin\n"},
    {0x38EA, "huan\nzhong\nqi\nzong\n"},
    {0x38EF, "xie\nxie\nze\nwei\n"},
    {0x38F5, "ta\nzhan\nning\n"},
    {0x38FA, "xin\nyi\nren\nshu\ncha\nzhuo\n"},
    {0x3901, "mian\nji\nfang\npei\nai\nfan\nao\nqin\nqia\nxiao\nfen\ngan\nqiao\nge\ntong\nchan\nyou\ngao\nben\nfu\n"
     "chu\nzhu\n"},
    {0x3918, "zhou\n"},
    {0x391A, "hang\nnin\njue\nchong\ncha\nkong\nlie\nli\nyu\n"},
    {0x3924, "yu\nhai\nli\nhou\ngong\nke\nyuan\nde\nhui\njiao\nguang\njiong\nzuo\nfu\nqie\nbei\nche\nci\nmang\nhan\n"
     "xi\nqiu\nhuang\n"},
    {0x393D, "chou\nsan\nyan\nzhi\nde\nte\nmen\nling\nshou\ntui\ncan\ndie\nche\npeng\nyi\nju\nji\nlai\ntian\nyuan\n"},
    {0x3952, "cai\nqi\nyu\nlian\ncong\n"},
    {0x395A, "yu\nji\nwei\nmi\nsui\nxie\nxu\nchi\nqiu\nhui\n"},
    {0x3965, "yu\nqie\nshun\nshui\nduo\nlou\n"},
    {0x396C, "pang\ntai\nzhou\nyin\nsao\nfei\nchen\nyuan\nyi\nhun\nse\nye\nmin\nfen\nhe\n"},
    {0x397C, "yin\nce\nni\nao\nfeng\nlian\nchang\nchan\nma\ndie\nhu\nlu\nai\nyi\nhua\nzha\nhu\ne\nhuo\nsun\nni\nxian\n"
     "li\nxian\nyan\nlong\nmen\njin\nji\n"},
    {0x399A, "bian\nyu\nhuo\nmiao\nchou\nmai\n"},
    {0x39A1, "le\njie\nwei\nyi\nxuan\nxi\ncan\nlan\nyin\nxie\nza\nluo\nling\nqian\nhuo\njian\nwo\n"},
    {0x39B4, "ge\nzhu\ndie\nyong\nji\nyang\nru\nxi\nshuang\nyu\nyi\nqian\nji\nqu\ntian\nshou\nqian\nmu\njin\nmao\n"
     "yin\ngai\npo\nxuan\nmao\nfang\nya\ngang\nsong\nhui\nyu\ngua\nguai\nliu\ne\nzi\nzi\nbi\nwa\nlan\nlie\n"},
    {0x39DF, "kuai\n"},
    {0x39E1, "hai\nyin\nzhu\nchong\nxian\nxuan\n"},
    {0x39E8, "qiu\npei\ngui\ner\ngong\nqiong\nhu\nlao\nli\nchen\nsan\nzhuo\nwo\npou\nkeng\ntun\npeng\nte\nta\nzhuo\n"
     "biao\ngu\nhu\n"},
    {0x3A00, "bing\nzhi\ndong\ndui\nzhou\nnei\nlin\npo\nji\nmin\nwei\nche\ngou\nbang\nru\ntan\nbu\nzong\nkui\nlao\n"
     "han\nying\nzhi\njie\nxing\nxie\nxun\nshan\nqian\nxie\nsu\nhai\nmi\nhun\npi\n"},
    {0x3A24, "hui\nna\nsong\nben\nchou\njie\nhuang\nlan\n"},
    {0x3A2D, "hu\ndou\nhuo\ngun\nyao\nce\ngui\njian\njian\ndao\njin\nma\nhui\nmian\ncan\nlue\npi\nyang\nju\nju\nque\n"},
    {0x3A43, "qian\nshai\n"},
    {0x3A46, "jiu\nhuo\nyun\nda\nxuan\nxiao\nfei\nce\nye\n"},
    {0x3A50, "den\n"},
    {0x3A52, "qin\nhui\ntun\n"},
    {0x3A56, "qiang\nxi\nni\nsai\nmeng\ntuan\nlan\nhao\nci\nzhai\nao\nluo\nmie\n"},
    {0x3A64, "fu\n"},
    {0x3A66, "xie\nbo\nhui\nqing\nxie\n"},
    {0x3A6D, "bo\nqian\npo\njiao\njue\nkun\nsong\nju\ne\nnie\nqian\ndie\ndie\n"},
    {0x3A7B, "qi\nzhi\nqi\nzhui\nku\nyu\nqin\nku\nhe\nfu\ngeng\ndi\nxian\ngui\nhe\nqun\nhan\ntong\nbo\nshan\nbi\nlu\n"
     "ye\nni\nchuai\nsan\ndiao\nlu\ntou\nlian\nke\nsan\nzhen\nchuai\nlian\nmao\n"},
    {0x3AA0, "qian\nkai\nshao\nxiao\nbi\nzha\nyin\nxi\nshan\nsu\nsa\nrui\nchuo\nlu\nling\ncha\n"},
    {0x3AB1, "huan\n"},
    {0x3AB4, "jia\nban\nhu\ndou\n"},
    {0x3AB9, "lou\nju\njuan\nke\nsuo\nluo\nzhe\nding\nduan\nzhu\nyan\npang\ncha\n"},
    {0x3ACA, "yi\n"},
    {0x3ACD, "you\nhui\nyao\nyao\nzhi\ngong\nqi\ngen\n"},
    {0x3AD7, "hou\nmi\nfu\nhu\nguang\ntan\ndi\n"},
    {0x3ADF, "yan\n"},
    {0x3AE2, "qu\n"},
    {0x3AE4, "chang\nming\ntao\nbao\nan\n"},
    {0x3AEB, "xian\n"},
    {0x3AEF, "mao\nlang\nnan\nbei\nchen\n"},
    {0x3AF5, "fei\nzhou\nji\njie\nshu\n"},
    {0x3AFB, "kun\ndie\nlu\n"},
    {0x3B02, "yu\ntai\nchan\nman\nmin\nhuan\nwen\nnuan\nhuan\nhou\njing\nbo\nxian\nli\njin\n"},
    {0x3B12, "mang\npiao\nhao\nyang\n"},
    {0x3B17, "xian\nsu\nwei\nche\nxi\njin\nceng\nhe\nfen\nshai\nling\n"},
    {0x3B23, "dui\nqi\npu\nyue\nbo\n"},
    {0x3B29, "hui\ndie\nyan\nju\njiao\nnan\nlie\nyu\nti\ntian\nwu\nhong\nxiao\nhao\n"},
    {0x3B38, "tiao\nzheng\n"},
    {0x3B3B, "huang\nfu\n"},
    {0x3B3F, "tun\n"},
    {0x3B41, "reng\njiao\n"},
    {0x3B44, "xin\n"},
    {0x3B47, "yuan\njue\nhua\n"},
    {0x3B4B, "bang\nmou\n"},
    {0x3B4E, "gang\nwei\n"},
    {0x3B51, "mei\nsi\nbian\nlu\nqu\n"},
    {0x3B58, "ge\nzhe\nlu\npai\nrong\nqiu\nlie\ngong\nxian\nxi\nxin\n"},
    {0x3B64, "niao\n"},
    {0x3B68, "xie\nlie\nfu\ncuo\nzhuo\nba\nzuo\nzhe\nzui\nhe\nji\n"},
    {0x3B74, "jian\n"},
    {0x3B78, "tu\nxian\nyan\ntang\nta\ndi\njue\nang\nhan\nxiao\nju\nwei\nbang\nzhui\nnie\ntian\nnai\n"},
    {0x3B8B, "you\nmian\n"},
    {0x3B8F, "nai\nsheng\ncha\nyan\ngen\nchong\nruan\njia\nqin\nmao\ne\nli\nchi\nzang\nhe\njie\nnian\n"},
    {0x3BA1, "guan\nhou\ngai\n"},
    {0x3BA5, "ben\nsuo\nwu\nji\nxi\nqiong\nhe\nweng\nxian\njie\nhun\npi\nshen\nchou\nzhen\n"},
    {0x3BB5, "zhan\nshuo\nji\nsong\nzhi\nben\n"},
    {0x3BBE, "lang\nbi\nxuan\npei\ndai\nqi\nzhi\npi\nchan\nbi\nsu\nhuo\nhen\njiong\nchuan\njiang\nnen\ngu\nfang\n"},
    {0x3BD3, "ta\ncui\nxi\nde\nxian\nkuan\nzhe\nta\nhu\ncui\nlu\njuan\nlu\nqian\npao\nzhen\n"},
    {0x3BE4, "li\ncao\nqi\n"},
    {0x3BE9, "ti\nling\nqu\nlian\nlu\nshu\ngong\nzhe\npao\njin\nqing\n"},
    {0x3BF6, "zong\npu\njin\nbiao\njian\ngun\n"},
    {0x3BFD, "bin\nzao\nlie\nli\nluo\nshen\nmian\njian\ndi\nbei\n"},
    {0x3C08, "lian\n"},
    {0x3C0A, "xian\npin\nque\nlong\nzui\n"},
    {0x3C10, "jue\nshan\nxue\n"},
    {0x3C14, "xie\n"},
    {0x3C16, "lan\nqi\nyi\nnuo\nli\nyue\n"},
    {0x3C1D, "yi\nchi\nji\nhang\nxie\nkeng\nzi\nhe\nxi\nqu\nhai\nxia\nhai\ngui\nchan\nxun\nxu\nshen\nkou\nxia\nsha\n"
     "yu\nya\npou\nzu\nyou\nzi\nlian\nxian\nxia\nyi\nsha\nyan\njiao\nxi\nchi\nshi\nkang\nyin\nhei\nyi\nxi\n"
     "se\njin\nye\nyou\nque\nye\nluan\nkun\nzheng\n"},
    {0x3C54, "xie\n"},
    {0x3C56, "cui\nxiu\nan\nxiu\ncan\nchuan\nzha\n"},
    {0x3C5E, "yi\npi\nku\nsheng\nlang\ntui\nxi\nling\nqi\nwo\nlian\ndu\nmen\nlan\nwei\nduan\nkuai\nai\nzai\nhui\nyi\n"
     "mo\nzi\nfen\npeng\n"},
    {0x3C78, "bi\nli\nlu\nluo\nhai\nzhen\ngai\nque\nzhen\nkong\ncheng\njiu\njue\nji\nling\n"},
    {0x3C88, "shao\nque\nrui\nchuo\nneng\nzhi\nlou\npao\n"},
    {0x3C92, "bao\nrong\nxian\nlei\nxiao\nfu\nqu\n"},
    {0x3C9A, "sha\nzhi\ntan\nrong\nsu\nying\nmao\nnai\nbian\n"},
    {0x3CA4, "shuai\ntang\nhan\nsao\nrong\n"},
    {0x3CAA, "deng\npu\njiao\ntan\n"},
    {0x3CAF, "ran\nning\nlie\ndie\ndie\nzhong\n"},
    {0x3CB6, "lu\ndan\nxi\ngui\nji\nni\nyi\nnian\nyu\nwang\nguo\nze\nyan\ncui\nxian\njiao\ntou\nfu\npei\n"},
    {0x3CCA, "you\nqiu\nya\nbu\nbian\nshi\nzha\nyi\nbian\n"},
    {0x3CD4, "dui\nlan\nyi\nchai\nchong\nxuan\nxu\nyu\nxiu\n"},
    {0x3CE0, "ta\nguo\n"},
    {0x3CE5, "long\nxie\nche\njian\ntan\npi\nzan\nxuan\nxian\nniao\n"},
    {0x3CF4, "mi\nji\nnou\nhu\nhua\nwang\nyou\nze\nbi\nmi\nqiang\nxie\nfan\nyi\ntan\nlei\nyong\n"},
    {0x3D06, "jin\nshe\nyin\nji\n"},
    {0x3D0B, "su\n"},
    {0x3D0E, "nai\nwang\nmian\nsu\nyi\nshai\nxi\nji\nluo\nyou\nmao\nzha\nsui\nzhi\nbian\nli\n"},
    {0x3D25, "qiao\nguan\nxi\nzhen\nyong\nnie\njun\nxie\nyao\nxie\nzhi\nneng\n"},
    {0x3D32, "si\nlong\nchen\nmi\nque\ndan\nshan\n"},
    {0x3D3C, "su\nxie\nbo\nding\nzu\n"},
    {0x3D42, "shu\nshe\nhan\ntan\ngao\n"},
    {0x3D4A, "na\nmi\nxun\nmen\njian\ncui\njue\nhe\nfei\nshi\nche\nshen\nnu\nping\nman\n"},
    {0x3D5D, "yi\nchou\n"},
    {0x3D60, "ku\nbao\nlei\nke\nsha\nbi\nsui\nge\npi\nyi\nxian\nni\nying\nzhu\nchun\nfeng\nxu\npiao\nwu\nliao\ncang\n"
     "zou\nzuo\nbian\nyao\nhuan\npai\nxiu\n"},
    {0x3D7D, "lei\nqing\nxiao\njiao\nguo\n"},
    {0x3D84, "yan\nxue\nzhu\nheng\nying\nxi\n"},
    {0x3D8C, "lian\nxian\nhuan\nyin\n"},
    {0x3D91, "lian\nshan\ncang\nbei\njian\nshu\nfan\ndian\n"},
    {0x3D9A, "ba\nyu\n"},
    {0x3D9E, "nang\nlei\nyi\ndai\n"},
    {0x3DA3, "chan\nchao\ngan\njin\nnen\n"},
    {0x3DAB, "liao\nmo\nyou\n"},
    {0x3DAF, "liu\nhan\n"},
    {0x3DB2, "yong\njin\nchi\nren\nnong\n"},
    {0x3DB9, "hong\ntian\n"},
    {0x3DBC, "ai\ngua\nbiao\nbo\nqiong\n"},
    {0x3DC2, "shu\nchui\nhui\nchao\nfu\nhui\ne\nwei\nfen\ntan\n"},
    {0x3DCD, "lun\nhe\nyong\nhui\n"},
    {0x3DD2, "yu\nzong\nyan\nqiu\nzhao\njiong\ntai\n"},
    {0x3DDF, "tui\nlin\njiong\nzha\nxing\nhu\n"},
    {0x3DE6, "xu\n"},
    {0x3DEA, "cui\nqing\nmo\n"},
    {0x3DEE, "zao\nbeng\nchi\n"},
    {0x3DF3, "yan\nge\nmo\nbei\njuan\ndie\nzhao\n"},
    {0x3DFB, "wu\nyan\n"},
    {0x3DFE, "jue\nxian\ntai\nhan\n"},
    {0x3E03, "dian\nji\njie\nkao\nzuan\n"},
    {0x3E09, "xie\nlai\nfan\nhuo\nxi\nnie\nmi\nran\ncuan\nyin\nmi\n"},
    {0x3E15, "jue\nqu\ntong\nwan\nzhe\nli\nshao\nkong\nxian\nzhe\nzhi\ntiao\nshu\nbei\nye\npian\nchan\nhu\nken\njiu\n"
     "an\nchun\nqian\nbei\nba\nfen\nke\ntuo\ntuo\nzuo\nling\n"},
    {0x3E35, "gui\nyan\nshi\nhou\nlie\nsha\nsi\n"},
    {0x3E3D, "bei\nren\ndu\nbo\nliang\nqian\nfei\nji\nzong\nhui\nhe\nli\nyuan\nyue\nxiu\nchan\ndi\nlei\njin\nchong\n"
     "si\npu\nyao\njiang\nhuan\nhuan\ntao\nru\nweng\nying\nrao\nyin\nshi\nyin\njue\ntun\nxuan\njia\nzhong\n"
     "qie\nzhu\ndiao\n"},
    {0x3E68, "you\n"},
    {0x3E6B, "yi\nshi\nyi\nmo\n"},
    {0x3E71, "que\nxiao\nwu\ngeng\nying\nting\nshi\nni\ngeng\nta\nwo\nju\nchan\npiao\nzhuo\nhu\nnao\nyan\ngou\nyu\n"
     "hou\n"},
    {0x3E87, "si\nchi\nhu\nyang\nweng\nxian\npin\nrong\nlou\nlao\nshan\nxiao\nze\nhai\nfan\nhan\nchan\nzhan\n"},
    {0x3E9A, "ta\nzhu\nnong\nhan\nyu\nzhuo\nyou\nli\nhuo\nxi\nxian\nchan\nlian\n"},
    {0x3EA8, "si\njiu\npu\nqiu\ngong\nzi\nyu\n"},
    {0x3EB1, "reng\nniu\nmei\nba\njiu\n"},
    {0x3EB7, "xu\nping\nbian\nmao\n"},
    {0x3EBF, "yi\nyu\n"},
    {0x3EC2, "ping\nqu\nbao\nhui\n"},
    {0x3EC9, "bu\nmang\nla\ntu\nwu\nli\nling\n"},
    {0x3ED1, "ji\njun\nzou\nduo\njue\ndai\nbei\n"},
    {0x3EDD, "la\nbin\nsui\ntu\nxue\n"},
    {0x3EE7, "duo\n"},
    {0x3EEA, "sui\nbi\ntu\nse\ncan\ntu\nmian\njin\nlu\n"},
    {0x3EF5, "zhan\nbi\nji\nzen\nxuan\nli\n"},
    {0x3EFD, "sui\nyong\nshu\n"},
    {0x3F02, "e\n"},
    {0x3F07, "qiong\nluo\nzhen\ntun\ngu\nyu\nlei\nbo\nnei\npian\nlian\ntang\nlian\nwen\ndang\nli\nting\nwa\nzhou\n"
     "gang\nxing\nang\nfan\npeng\nbo\ntuo\nshu\nyi\nbo\nqie\ntou\ngong\ntong\nhan\ncheng\njie\nhuan\nxing\n"
     "dian\nchai\ndong\npi\nruan\nlie\nsheng\nou\ndi\nyu\nchuan\nrong\nkang\ntang\ncong\npiao\nchuang\nlu\n"
     "tong\nzheng\nli\nsa\npan\nsi\n"},
    {0x3F46, "dang\nhu\nyi\nxian\nxie\nluo\nliu\n"},
    {0x3F4E, "tan\ngan\n"},
    {0x3F51, "tan\n"},
    {0x3F55, "you\nnan\n"},
    {0x3F58, "gang\njun\nchi\ngou\nwan\nli\nliu\nlie\nxia\nbei\nan\nyu\nju\nrou\nxun\nzi\ncuo\ncan\nzeng\nyong\nfu\n"
     "ruan\n"},
    {0x3F6F, "xi\nshu\njiao\njiao\nxu\nzhang\n"},
    {0x3F77, "shui\nchen\nfan\nji\nzhi\n"},
    {0x3F7D, "gu\nwu\n"},
    {0x3F80, "qie\nshu\nhai\ntuo\ndu\nzi\nran\nmu\nfu\nling\nji\nxiu\nxuan\nnai\nya\njie\nli\nda\nru\nyuan\nlu\nshen\n"
     "li\nliang\ngeng\nxin\nxie\nqin\nqie\nche\nyou\nbu\nkuang\nque\nai\nqin\nqiang\nchu\npei\nkuo\nyi\nguai\n"
     "sheng\npian\n"},
    {0x3FAD, "zhou\nhuang\nhui\nhu\nbei\n"},
    {0x3FB4, "zha\nji\ngu\nxi\ngao\nchai\nma\nzhu\ntui\nzhui\nxian\nlang\n"},
    {0x3FC3, "zhi\nai\nxian\nguo\nxi\n"},
    {0x3FC9, "tui\ncan\nsao\nxian\njie\nfen\nqun\n"},
    {0x3FD1, "yao\ndao\njia\nlei\nyan\nlu\ntui\nying\npi\nluo\nli\nbie\n"},
    {0x3FDE, "mao\nbai\nhuang\n"},
    {0x3FE2, "yao\nhe\nchun\nhe\nning\nchou\nli\ntang\nhuan\nbi\nba\nche\nyang\nda\nao\nxue\n"},
    {0x3FF3, "zi\nda\nran\nbang\ncuo\nwan\nta\nbao\ngan\nyan\nxi\nzhu\nya\nfan\nyou\nan\ntui\nmeng\nshe\njin\ngu\nji\n"
     "qiao\njiao\nyan\nxi\nkan\nmian\nxuan\nshan\nwo\nqian\nhuan\nren\nzhen\ntian\njue\nxie\nqi\nang\nmei\n"
     "gu\n"},
    {0x401E, "tao\nfan\nju\nchan\nshun\nbi\nmao\nshuo\ngu\nhong\nhua\nluo\nhang\njia\nquan\ngai\nhuang\nbu\ngu\nfeng\n"
     "mu\nai\nying\nshun\nliang\njie\nchi\njie\nchou\nping\nchen\nyan\ndu\ndi\n"},
    {0x4041, "liang\nxian\nbiao\nxing\nmeng\nye\nmi\nqi\nqi\nwo\nxie\nyu\nqia\ncheng\nyao\nying\nyang\nji\nzong\n"
     "xuan\nmin\nlou\nkai\nyao\nyan\nsun\ngui\nhuang\nying\nsheng\ncha\nlian\n"},
    {0x4062, "xuan\nchuan\nche\nni\nqu\nmiao\nhuo\nyu\nzhan\nhu\nceng\nbiao\nqian\nxi\njiang\nkou\nmai\nmang\nzhan\n"
     "bian\nji\njue\nnang\nbi\nshi\nshuo\nmo\nlie\nmie\nmo\nxi\nchan\nqu\njiao\nhuo\nxian\nxu\nniu\ntong\n"
     "hou\nyu\n"},
    {0x408C, "chong\nbo\nzuan\ndiao\nzhuo\nji\nqia\n"},
    {0x4094, "xing\nhui\nshi\nku\n"},
    {0x4099, "dui\nyao\nyu\nbang\njie\nzhe\njia\nshi\ndi\ndong\nci\nfu\nmin\nzhen\nzhen\n"},
    {0x40A9, "yan\nqiao\nhang\ngong\nqiao\nlue\nguai\nla\nrui\nfa\ncuo\nyan\ngong\njie\nguai\nguo\nsuo\nwo\nzheng\n"
     "nie\ndiao\nlai\nta\ncui\nya\ngun\n"},
    {0x40C5, "di\n"},
    {0x40C7, "mian\njie\nmin\nju\nyu\nzhen\nzhao\nzha\nxing\n"},
    {0x40D1, "ban\nhe\ngou\nhong\nlao\nwu\nbo\nkeng\nlu\ncu\nlian\nyi\nqiao\nshu\n"},
    {0x40E0, "xuan\njin\nqin\nhui\nsu\nchuang\ndun\nlong\n"},
    {0x40E9, "nao\ntan\ndan\nwei\ngan\nda\nli\nca\nxian\npan\nla\nzhu\nniao\nhuai\nying\nxian\nlan\nmo\nba\n"},
    {0x40FD, "gui\nbi\nfu\nhuo\nyi\nliu\nyang\nyin\njuan\nhuo\ncheng\ndou\ne\n"},
    {0x410B, "yan\nzhui\nzha\nqi\nyu\nquan\nhuo\nnie\nhuang\nju\nshe\n"},
    {0x4118, "peng\nming\ncao\nlou\nli\nchuang\n"},
    {0x411F, "cui\nshan\ndan\nqi\n"},
    {0x4124, "lai\nling\nliao\nreng\nyu\nyi\ndiao\nqi\nyi\nnian\nfu\njian\nya\nfang\nrui\nxian\n"},
    {0x4136, "bi\nshi\npo\nnian\nzhi\ntao\ntian\ntian\nru\nyi\nlie\nan\nhe\nqiong\nli\ngui\nzi\nsu\nyuan\nya\ncha\n"
     "wan\njuan\nting\nyou\nhui\njian\nrui\nmang\nju\nzi\nju\nan\nsui\nlai\nhun\nquan\nchang\nduo\nkong\nne\n"
     "can\nti\nxu\njiu\nhuang\nqi\njie\nmao\nyan\n"},
    {0x4169, "zhi\ntui\n"},
    {0x416C, "ai\npang\ncang\ntang\nen\nhun\nqi\nchu\nsuo\nzhuo\nnou\ntu\nshen\nlou\nbiao\nli\nman\nxin\ncen\nhuang\n"
     "mei\ngao\nlian\ndao\nzhan\nzi\n"},
    {0x4188, "zhi\nba\ncui\nqiu\n"},
    {0x418D, "long\nxian\nfei\nguo\ncheng\njiu\ne\nchong\nyue\nhong\nyao\nya\nyao\ntong\nzha\nyou\nxue\nyao\nke\n"
     "huan\nlang\nyue\nchen\n"},
    {0x41A6, "shen\n"},
    {0x41A8, "ning\nming\nhong\nchuang\nyun\nxuan\njin\nzhuo\nyu\ntan\nkang\nqiong\n"},
    {0x41B5, "cheng\njiu\nxue\nzheng\nchong\npan\nqiao\n"},
    {0x41BD, "qu\nlan\nyi\nrong\nsi\nqian\nsi\n"},
    {0x41C5, "fa\n"},
    {0x41C7, "meng\nhua\n"},
    {0x41CB, "hai\nqiao\nchu\nque\ndui\nli\nba\njie\nxu\nluo\n"},
    {0x41D6, "yun\nzhong\nhu\nyin\npo\nzhi\nqian\n"},
    {0x41DE, "gan\njian\nzhu\nzhu\nku\nnie\nrui\nze\nang\nzhi\ngong\nyi\nchi\nji\nzhu\nlao\nren\nrong\nzheng\nna\nce\n"},
    {0x41F5, "yi\njue\nbie\ncheng\njun\ndou\nwei\nyi\nzhe\nyan\n"},
    {0x4200, "san\nlun\nping\nzhao\nhan\nyu\ndai\nzhao\nfei\nsha\nling\nta\nqu\nmang\nye\nbao\ngui\ngua\nnan\nge\n"},
    {0x4215, "shi\nke\nsuo\nci\nzhou\ntai\nkuai\nqin\nxu\ndu\nce\nhuan\ncong\nsai\nzheng\nqian\njin\nzong\nwei\n"},
    {0x422A, "xi\nna\npu\nsou\nju\nzhen\nshao\ntao\nban\nta\nqian\nweng\nrong\nluo\nhu\nsou\nzhong\npu\nmie\njin\n"
     "shao\nmi\nshu\nling\nlei\njiang\nleng\nzhi\ndiao\n"},
    {0x4248, "san\ngu\nfan\nmei\nsui\njian\ntang\nxie\nku\nwu\nfan\nluo\ncan\nceng\nling\nyi\ncong\nyun\nmeng\nyu\n"
     "zhi\nyi\ndan\nhuo\nwei\ntan\nse\nxie\nsou\nsong\nqian\nliu\nyi\n"},
    {0x426A, "lei\nli\nfei\nlie\nlin\nxian\nxiao\nou\nmi\nxian\nrang\nzhuan\nshuang\nyan\nbian\nling\nhong\nqi\nliao\n"
     "ban\nbi\nhu\nhu\n"},
    {0x4282, "ce\npei\nqiong\nming\njiu\nbu\nmei\nsan\nwei\n"},
    {0x428D, "li\nquan\n"},
    {0x4290, "hun\nxiang\n"},
    {0x4293, "shi\nying\n"},
    {0x4296, "nan\nhuang\njiu\nyan\n"},
    {0x429B, "sa\ntuan\nxie\nzhe\nmen\nxi\nman\n"},
    {0x42A3, "huang\ntan\nxiao\nye\nbi\nluo\nfan\nli\ncui\nchua\ndao\ndi\nkuang\nchu\nxian\nchan\nmi\nqian\nqiu\n"
     "zhen\n"},
    {0x42BA, "hu\ngan\nchi\nguai\nmu\nbo\nhua\ngeng\nyao\nmao\nwang\n"},
    {0x42C8, "ru\nxue\nzheng\nmin\njiang\n"},
    {0x42CE, "zhan\nzuo\nyue\nlie\n"},
    {0x42D3, "zhou\nbi\nren\nyu\n"},
    {0x42D8, "chuo\ner\nyi\nmi\nqing\n"},
    {0x42DE, "wang\nji\nbu\n"},
    {0x42E2, "bie\nfan\nyue\nli\nfan\nqu\nfu\ner\ne\nzheng\ntian\nyu\njin\nqi\nju\nlai\nche\nbei\nniu\nyi\nxu\nmou\n"
     "xun\nfu\n"},
    {0x42FB, "nin\nting\nbeng\nzha\nwei\nke\nyao\nou\nxiao\ngeng\ntang\ngui\nhui\nta\n"},
    {0x430A, "yao\nda\nqi\njin\nlue\nmi\nmi\njian\nlu\nfan\nou\nmi\njie\nfu\nbie\nhuang\nsu\nyao\nnie\njin\nlian\nbo\n"
     "jian\nti\nling\nzuan\nshi\nyin\ndao\nchou\nca\nmie\nyan\nlan\nchong\njiao\nshuang\nquan\nnie\nluo\n"},
    {0x4333, "shi\nluo\nzhu\n"},
    {0x4337, "chou\njuan\njiong\ner\nyi\nrui\ncai\nren\nfu\nlan\nsui\nyu\nyou\ndian\nling\nzhu\nta\nping\nzhai\njiao\n"
     "chui\nbu\nkou\ncun\n"},
    {0x4350, "han\nhan\nmou\nhu\ngong\ndi\nfu\nxuan\nmi\nmei\nlang\ngu\nzhao\nta\nyu\nzong\nli\nlu\nwu\nlei\nji\nli\n"
     "li\n"},
    {0x4368, "po\nyang\nwa\ntuo\npeng\n"},
    {0x436E, "zhao\ngui\n"},
    {0x4371, "xu\nnai\nque\nwei\nzheng\ndong\nwei\nbo\n"},
    {0x437A, "huan\nxuan\nzan\nli\nyan\nhuang\nxue\nhu\nbao\nran\nxiao\npo\nliao\nzhou\nyi\nxu\nluo\nkao\nchu\n"},
    {0x438E, "na\nhan\nchao\nlu\nzhan\nta\nfu\nhong\nzeng\nqiao\nsu\npin\nguan\n"},
    {0x439C, "hun\nchu\n"},
    {0x439F, "er\ner\nruan\nqi\nsi\nju\n"},
    {0x43A6, "yan\nbang\nye\nzi\nne\nchuang\nba\ncao\nti\nhan\nzuo\nba\nzhe\nwa\ngeng\nbi\ner\nzhu\nwu\nwen\nzhi\n"
     "zhou\nlu\nwen\ngun\nqiu\nla\nzai\nsou\nmian\ndi\nqi\ncao\npiao\nlian\nshi\nlong\nsu\nqi\nyuan\nfeng\n"
     "xu\njue\ndi\npian\nguan\nniu\nren\nzhen\ngai\npi\ntan\nchao\nchun\nhe\nzhuan\nmo\nbie\nqi\nshi\nbi\n"
     "jue\nsi\n"},
    {0x43E6, "gua\nna\nhui\nxi\ner\nxiu\nmou\n"},
    {0x43EE, "xi\nzhi\nrun\nju\ndie\nzhe\nshao\nmeng\nbi\nhan\nyu\nxian\npang\nneng\ncan\nbu\n"},
    {0x43FF, "qi\nji\nzhuo\nlu\njun\nxian\nxi\ncai\nwen\nzhi\nzi\nkun\ncong\ntian\nchu\ndi\nchun\nqiu\nzhe\nzha\nrou\n"
     "bin\nji\nxi\nzhu\njue\nge\nji\nda\nchen\nsuo\nruo\nxiang\nhuang\nqi\nzhu\nsun\nchai\nweng\nke\nkao\ngu\n"
     "gai\nfan\ncong\ncao\nzhi\nchan\nlei\nxiu\nzhai\nzhe\nyu\ngui\ngong\nzan\ndan\nhuo\nsou\ntan\ngu\nxi\n"
     "man\nduo\nao\npi\nwu\nai\nmeng\npi\nmeng\nyang\nzhi\nbo\nying\nwei\nrang\nlan\nyan\nchan\nquan\nzhen\n"
     "pu\n"},
    {0x4453, "tai\nfei\nshu\n"},
    {0x4457, "dang\ncuo\ntan\ntian\nchi\nta\njia\nshun\nhuang\nliao\n"},
    {0x4463, "chen\njin\ne\ngou\nfu\nduo\n"},
    {0x446A, "e\nbeng\ntao\ndi\n"},
    {0x446F, "di\nbu\nwan\nzhao\nlun\nqi\nmu\nqian\n"},
    {0x4478, "zong\nsou\n"},
    {0x447B, "you\nzhou\nta\n"},
    {0x447F, "su\nbu\nxi\njiang\ncao\nfu\nteng\nche\nfu\nfei\nwu\nxi\nyang\nming\npang\nmang\nseng\nmeng\ncao\ntiao\n"
     "kai\nbai\nxiao\nxin\nqi\n"},
    {0x449A, "shao\nhuan\nniu\nxiao\nchen\ndan\nfeng\nyin\nang\nran\nri\nman\nfan\nqu\nshi\nhe\nbian\ndai\nmo\ndeng\n"},
    {0x44B0, "kuang\n"},
    {0x44B2, "cha\nduo\nyou\nhao\n"},
    {0x44B7, "gua\nxue\nlei\njin\nqi\nqu\nwang\nyi\nliao\n"},
    {0x44C2, "yan\nyi\nyin\nqi\nzhe\nxi\nyi\nye\nwu\nzhi\nzhi\nhan\nchuo\nfu\nchun\nping\nkuai\nchou\n"},
    {0x44D5, "tuo\nqiong\ncong\ngao\nkua\nqu\nqu\nzhi\nmeng\nli\nzhou\nta\nzhi\ngu\nliang\nhu\nla\ndian\nci\nying\n"},
    {0x44EB, "qi\nzhuo\ncha\nmao\ndu\nyin\nchai\nrui\nhen\nruan\nfu\nlai\nxing\njian\nyi\nmei\n"},
    {0x44FC, "mang\nji\nsuo\nhan\n"},
    {0x4501, "li\nzi\nzu\nyao\nge\nli\nqi\ngong\nli\nbing\nsuo\n"},
    {0x450E, "su\nchou\njian\nxie\nbei\nxu\njing\npu\nling\nxiang\nzuo\ndiao\nchun\nqing\nnan\nzhai\nlu\nyi\nshao\n"
     "yu\nhua\nli\npa\n"},
    {0x4527, "li\n"},
    {0x452A, "shuang\n"},
    {0x452C, "yi\nning\nsi\nku\nfu\nyi\ndeng\nran\nce\n"},
    {0x4536, "ti\nqin\nbiao\nsui\nwei\ndun\nse\nai\nqi\nzun\nkuan\nfei\n"},
    {0x4543, "yin\n"},
    {0x4545, "sao\ndou\nhui\nxie\nze\ntan\ntang\nzhi\nyi\nfu\ne\n"},
    {0x4551, "jun\njia\ncha\nxian\nman\n"},
    {0x4557, "bi\nling\njie\nkui\njia\n"},
    {0x455D, "cheng\nlang\nxing\nfei\nlu\nzha\nhe\nji\nni\nying\nxiao\nteng\nlao\nze\nkui\n"},
    {0x456D, "qian\nju\npiao\nfan\ntou\nlin\nmi\nzhuo\nxie\nhu\nmi\njie\nza\ncong\nli\nran\nzhu\nyin\nhan\n"},
    {0x4581, "yi\nluan\nyue\nran\nling\nniang\nyu\nnue\n"},
    {0x458A, "yi\nnue\nyi\nqian\nxia\nchu\nyin\nmi\nxi\nna\nkan\nzu\nxia\nyan\ntu\nti\nwu\nsuo\nyin\nchong\nzhou\n"
     "mang\nyuan\nnu\nmiao\nzao\nwan\nli\nqu\nna\nshi\nbi\nzi\nbang\n"},
    {0x45AD, "juan\nxiang\nkui\npai\nkuang\nxun\nzha\nyao\nkun\nhui\nxi\ne\nyang\ntiao\nyou\njue\nli\n"},
    {0x45BF, "li\ncheng\nji\nhu\nzhan\nfu\nchang\nguan\nju\nmeng\nchang\ntan\nmou\nxing\nli\nyan\nsou\nshi\nyi\nbing\n"
     "cong\nhou\nwan\ndi\nji\nge\nhan\nbo\nxiu\nliu\ncan\ncan\nyi\nxuan\nyan\nzao\nhan\nyong\nzong\n"},
    {0x45E7, "kang\nyu\nqi\nzhe\nma\n"},
    {0x45EE, "shuang\njin\nguan\npu\nlin\n"},
    {0x45F4, "ting\njiang\nla\nyi\nyong\nci\nyan\njie\nxun\nwei\nxian\nning\nfu\nge\n"},
    {0x4603, "mo\nzhu\nnai\nxian\nwen\nli\ncan\nmie\njian\nni\nchai\nwan\nxu\nnu\nmai\nzui\nkan\nka\nhang\n"},
    {0x4618, "yu\nwei\nzhu\n"},
    {0x461D, "yi\n"},
    {0x461F, "diao\nfu\nbi\nzhu\nzi\nshu\nxia\nni\n"},
    {0x4628, "jiao\nxun\nchong\nnou\nrong\nzhi\nsang\n"},
    {0x4630, "shan\nyu\n"},
    {0x4633, "jin\n"},
    {0x4635, "lu\nhan\nbie\nyi\nzui\nzhan\nyu\nwan\nni\nguan\njue\nbeng\ncan\n"},
    {0x4643, "duo\nqi\nyao\nkui\nruan\nhou\nxun\nxie\n"},
    {0x464C, "kui\n"},
    {0x464E, "xie\nbo\nke\ncui\nxu\nbai\nou\nzong\n"},
    {0x4657, "ti\nchu\nchi\nniao\nguan\nfeng\nxie\ndeng\nwei\njue\nkui\nzeng\nsa\nduo\nling\nmeng\n"},
    {0x4668, "guo\nmeng\nlong\n"},
    {0x466C, "ying\n"},
    {0x466E, "guan\ncu\nli\ndu\n"},
    {0x4673, "biao\nqian\nxi\n"},
    {0x4677, "de\nde\nxian\nlian\n"},
    {0x467C, "shao\nxie\nshi\nwei\n"},
    {0x4682, "he\nyou\nlu\nlai\nying\nsheng\njuan\nqi\njian\nyun\n"},
    {0x468D, "qi\n"},
    {0x468F, "lin\nji\nmai\nchuang\nnian\nbin\nli\nling\ngang\ncheng\nxuan\nxian\nhu\nbi\nzu\ndai\ndai\nhun\nsai\n"
     "che\nti\n"},
    {0x46A5, "nuo\nzhi\nliu\nfei\njiao\nguan\nxi\nlin\nxuan\nreng\ntao\npi\nxin\nshan\nzhi\nwa\ntou\ntian\nyi\nxie\n"
     "pi\nyao\nyao\nnu\nhao\nnin\nyin\nfan\nnan\nyao\nwan\nyuan\nxia\nzhou\nyuan\nshi\nmian\nxi\nji\ntao\n"
     "fei\nxue\nni\nci\nmi\nbian\njian\nna\nyu\ne\nzhi\nren\nxu\nlue\nhui\nxun\nnao\nhan\njia\ndou\nhua\ntu\n"
     "ping\ncu\nxi\nsong\nmi\nxin\nwu\nqiong\nzhang\ntao\nxing\njiu\nju\nhun\nti\nman\nyan\nji\nshou\nlei\n"
     "wan\nche\ncan\njie\nyou\nhui\nzha\nsu\nge\nnao\nxi\n"},
    {0x4703, "dui\nchi\nwei\nzhe\ngun\nchao\nchi\nzao\nhui\nluan\nliao\nlao\ntuo\nhui\nwu\nao\nshe\nsui\nmai\ntan\n"
     "xin\njing\nan\nta\nchan\nwei\ntuan\nji\nchen\nche\nyu\nxian\nxin\n"},
    {0x4727, "nao\n"},
    {0x4729, "yan\nqiu\njiang\nsong\njun\nliao\nju\n"},
    {0x4731, "man\nlie\n"},
    {0x4734, "chu\nchi\nxiang\nqin\nmei\nshu\nchai\nchi\ngu\nyu\nyin\n"},
    {0x4740, "liu\nlao\nshu\nzhe\nshuang\nhui\n"},
    {0x4748, "e\n"},
    {0x474A, "sha\nzong\njue\njun\ntuan\nlou\nwei\nchong\nzhu\nlie\n"},
    {0x4755, "zhe\nzhao\n"},
    {0x4758, "yi\nchu\nni\nbo\nsuan\nyi\nhao\nya\nhuan\nman\nman\nqu\nlao\nhao\nzhong\nmin\nxian\nzhen\nshu\nzuo\n"
     "zhu\ngou\nxuan\nyi\nzhi\nxie\njin\ncan\n"},
    {0x4775, "bu\nliang\nzhi\nji\nwan\nguan\nju\njing\nai\nfu\ngui\nhou\nyan\nruan\nzhi\nbiao\nyi\nsuo\ndie\ngui\n"
     "sheng\nxun\nchen\nshe\nqing\n"},
    {0x4790, "chun\nhong\ndong\ncheng\nwei\nru\nshu\ncai\nji\nza\nqi\nyan\nfu\nyu\nfu\npo\nzhi\ntan\nzuo\nche\nqu\n"
     "you\nhe\nhou\ngui\ne\njiang\nyun\ntou\ncun\ntu\nfu\nzuo\nhu\n"},
    {0x47B3, "bo\nzhao\njue\ntang\njue\nfu\nhuang\nchun\nyong\nchui\nsuo\nchi\nqian\ncai\nxiao\nman\ncan\nqi\njian\n"
     "bi\nji\nzhi\nzhu\nqu\nzhan\nji\nbian\n"},
    {0x47CF, "li\nli\nyue\nquan\ncheng\nfu\ncha\ntang\nshi\nhang\nqie\nqi\nbo\nna\ntou\nchu\ncu\nyue\nzhi\nchen\nchu\n"
     "bi\nmeng\nba\ntian\nmin\nlie\nfeng\ncheng\nqiu\ntiao\nfu\nkuo\njian\n"},
    {0x47F4, "zhen\nqiu\nzuo\nchi\nkui\nlie\nbei\ndu\nwu\n"},
    {0x47FE, "zhuo\nlu\ntang\n"},
    {0x4802, "chu\nliang\ntian\nkun\nchang\njue\ntu\nhuan\nfei\nbi\n"},
    {0x480D, "xia\nwo\nji\nqu\nkui\nhu\nqiu\nsui\ncai\n"},
    {0x4817, "qiu\npi\npang\nwa\nyao\nrong\nxun\ncu\ndie\nchi\ncuo\nmeng\nxuan\nduo\nbie\nzhe\nchu\nchan\ngui\nduan\n"
     "zou\ndeng\nlai\nteng\nyue\nquan\nzhu\nling\nchen\nzhen\nfu\nshe\ntiao\nkua\nai\n"},
    {0x483B, "qiong\nshu\nhai\nshan\nwai\nzhan\nlong\njiu\nli\n"},
    {0x4845, "chun\nrong\nyue\njue\nkang\nfan\nqi\nhong\nfu\nlu\nhong\ntuo\nmin\ntian\njuan\nqi\nzheng\nqing\ngong\n"
     "tian\nlang\nmao\nyin\nlu\nyuan\nju\npi\n"},
    {0x4861, "xie\nbian\nhun\nzhu\nrong\nsang\nwu\ncha\nkeng\nshan\npeng\nman\nxiu\n"},
    {0x486F, "cong\nkeng\nzhuan\nchan\nsi\nchong\nsui\nbei\nkai\n"},
    {0x4879, "zhi\nwei\nmin\nling\nzuan\nnie\nling\nqi\nyue\n"},
    {0x4883, "yi\nxi\nchen\n"},
    {0x4887, "rong\nchen\nnong\nyou\nji\nbo\nfang\n"},
    {0x4890, "cu\ndi\njiao\nyu\nhe\nxu\nyu\nqu\n"},
    {0x4899, "bai\ngeng\njiong\n"},
    {0x489D, "ya\nshu\nyou\nsong\nye\ncang\nyao\nshu\nyan\nshuai\nliao\ncong\nyu\nbo\nsui\n"},
    {0x48AD, "yan\nlei\nlin\nti\ndu\nyue\nji\n"},
    {0x48B5, "yun\n"},
    {0x48B8, "ju\nju\nchu\nchen\ngong\nxiang\nxian\nan\ngui\nyu\nlei\n"},
    {0x48C4, "tu\nchen\nxing\nqiu\nhang\n"},
    {0x48CA, "dang\ncai\ndi\nyan\nzi\n"},
    {0x48D0, "ying\nchan\n"},
    {0x48D3, "li\nsuo\nma\nma\n"},
    {0x48D8, "tang\npei\nlou\nqi\ncuo\ntu\ne\ncan\njie\nyi\nji\ndang\njue\nbi\nlei\nyi\nchun\nchun\npo\nli\nzai\ntai\n"
     "po\ncu\nju\nxu\nfan\n"},
    {0x48F4, "xu\ner\nhuo\nzhu\nran\nfa\njuan\nhan\nliang\nzhi\nmi\nyu\n"},
    {0x4901, "cen\nmei\nyin\nmian\ntu\nkui\n"},
    {0x4909, "mi\nrong\nyu\nqiang\nmi\nju\npi\njin\nwang\nji\nmeng\njian\nxue\nbao\ngan\nchan\nli\nli\nqiu\ndun\n"
     "ying\nyun\nchen\nzhi\nran\n"},
    {0x4923, "lue\nkai\ngui\nyue\nhui\npi\ncha\nduo\nchan\nsha\nshi\nshe\nxing\nying\nshi\nchi\nye\nhan\nfei\nye\n"
     "yan\nzuan\nsou\njin\nduo\nxian\nguan\ntao\nqie\nchan\nhan\nmeng\nyue\ncu\nqian\njin\nshan\nmu\nyuan\n"},
    {0x494B, "peng\nzheng\nzhi\nchun\nyu\nmou\nwan\njiang\nqi\nsu\npie\ntian\nkuan\ncu\nsui\n"},
    {0x495B, "jie\njian\nao\njiao\nye\n"},
    {0x4961, "ye\nlong\nzao\nbao\nlian\n"},
    {0x4967, "huan\nlu\nwei\nxian\ntie\nbo\nzheng\nzhu\nbei\nmeng\nxie\nou\nyou\n"},
    {0x4975, "xiao\nli\nzha\nmi\n"},
    {0x497A, "ye\n"},
    {0x497D, "po\nxie\n"},
    {0x4982, "shan\nzhuo\n"},
    {0x4985, "shan\njue\nji\njie\n"},
    {0x498A, "niao\nao\nchu\nwu\nguan\nxie\nting\nxue\ndang\nzhan\ntan\npeng\nxie\nxu\nxian\nsi\nkua\nzheng\nwu\nhuo\n"
     "run\nwen\ndu\nhuan\nkuo\nfu\nchuai\nxian\nqin\nqie\nlan\n"},
    {0x49AA, "ya\nying\nque\nhang\nchun\nzhi\n"},
    {0x49B1, "wei\nyan\nxiang\nyi\nni\nzheng\nchuai\n"},
    {0x49B9, "shi\nding\nzi\njue\nxu\nyuan\n"},
    {0x49C1, "xu\ndao\ntian\nge\nyi\nhong\nyi\n"},
    {0x49C9, "li\nku\nxian\nsui\nxi\nxuan\n"},
    {0x49D1, "di\nlai\nzhou\nnian\ncheng\njian\nbi\nzhuan\nling\nhao\nbang\ntang\nchi\nma\nxian\nshuan\nyong\nqu\n"},
    {0x49E4, "pu\nhui\nwei\nyi\nye\n"},
    {0x49EA, "che\nhao\nbin\n"},
    {0x49EE, "xian\nchan\nhun\n"},
    {0x49F2, "han\nci\nzhi\nqi\nkui\nrou\n"},
    {0x49F9, "ying\nxiong\n"},
    {0x49FC, "hu\ncui\n"},
    {0x49FF, "que\ndi\nwu\nqiu\n"},
    {0x4A04, "yan\nliao\nbi\n"},
    {0x4A08, "bin\n"},
    {0x4A0A, "yuan\nnue\nbao\nying\nhong\nci\nqia\nti\nyu\nlei\nbao\n"},
    {0x4A16, "ji\nfu\nxian\ncen\nhu\nse\nbeng\nqing\nyu\nwa\nai\nhan\ndan\nge\ndi\nhuo\npang\n"},
    {0x4A28, "zhui\nling\nmai\nmai\nlian\nxiao\nxue\nzhen\npo\nfu\nnou\nxi\ndui\ndan\nyun\nxian\nyin\nshu\ndui\nbeng\n"
     "hu\nfei\nfei\nza\nbei\nfei\nxian\nshi\nmian\nzhan\nzhan\nzhan\nhui\nfu\nwan\nmo\nqiao\nliao\n"},
    {0x4A4F, "mie\nhu\nhong\nyu\nqi\nduo\nang\n"},
    {0x4A57, "ba\ndi\nxuan\ndi\nbi\nzhou\npao\ntie\nyi\n"},
    {0x4A61, "jia\nzhi\ntu\nxie\ndan\ntiao\nxie\nchang\nyuan\nguan\nliang\nbeng\n"},
    {0x4A6E, "lu\nji\nxuan\nshu\ndu\nsou\nhu\nyun\nchan\nbang\nrong\ne\nweng\nba\nfeng\nyu\nzhe\nfen\nguan\nbu\nge\n"
     "dun\nhuang\ndu\nti\nbo\nqian\nlie\nlong\nwei\nzhan\nlan\nsui\nna\nbi\ntuo\nzhu\ndie\nbu\nju\npo\nxia\n"
     "wei\npo\nda\nfan\nchan\nhu\nza\n"},
    {0x4AA4, "fan\nxie\nhong\nchi\nbao\nyin\n"},
    {0x4AAB, "jing\nbo\nruan\nchou\nying\nyi\ngai\nkun\nyun\nzhen\nya\nju\nhou\nmin\nbai\nge\nbian\nzhuo\nhao\nzhen\n"
     "sheng\ngen\nbi\nduo\nchun\nchua\nsan\ncheng\nran\nchen\nmao\npei\nwei\npi\nfu\nzhuo\nqi\nlin\nyi\nmen\n"
     "wu\nqi\ndie\nchen\nxia\nhe\nsang\ngua\nhou\nao\nfu\nqiao\nhun\npi\nyan\nsi\nxi\nming\nkui\nge\n"},
    {0x4AE8, "ao\nsan\nshuang\nlou\nzhen\nhui\nchan\n"},
    {0x4AF0, "lin\nna\nhan\ndu\njin\nmian\nfan\ne\nchao\nhong\nhong\nyu\nxue\npao\nbi\nchao\nyou\nyi\nxue\nsa\nxu\n"
     "li\nli\nyuan\ndui\nhuo\nsha\nleng\npou\nhu\nguo\nbu\nrui\nwei\nsou\nan\nyu\nxiang\nheng\nyang\nxiao\n"
     "yao\n"},
    {0x4B1B, "bi\n"},
    {0x4B1D, "heng\ntao\nliu\n"},
    {0x4B21, "zhu\n"},
    {0x4B23, "xi\nzan\nyi\ndou\nyuan\njiu\n"},
    {0x4B2A, "bo\nti\nying\n"},
    {0x4B2E, "yi\nnian\nshao\nben\ngou\nban\nmo\ngai\nen\nshe\n"},
    {0x4B39, "zhi\nyang\njian\nyuan\nshui\nti\nwei\nxun\nzhi\nyi\nren\nshi\nhu\nne\nye\njian\nsui\nying\nbao\nhu\nhu\n"
     "ye\n"},
    {0x4B50, "yang\nlian\nxi\nen\ndui\nzan\nzhu\nying\nying\njin\nchuang\ndan\n"},
    {0x4B5D, "kuai\nyi\nye\njian\nen\nning\nci\nqian\nxue\nbo\nmi\nshui\nmo\nliang\nqi\nqi\nshou\nfu\nbo\nbeng\nbie\n"
     "yi\nwei\nhuan\nfan\nqi\nmao\nfu\nang\nang\nfu\nqi\nqun\ntuo\nyi\nbo\npian\nba\n"},
    {0x4B84, "xuan\n"},
    {0x4B87, "yu\nchi\nlu\nyi\nli\n"},
    {0x4B8D, "niao\nxi\nwu\n"},
    {0x4B91, "lei\npu\nzhuo\nzui\nzhuo\nchang\nan\ner\nyu\nleng\nfu\nzha\nhun\nchun\nsou\nbi\nbi\nzha\n"},
    {0x4BA4, "he\nli\n"},
    {0x4BA7, "han\nzai\ngu\ncheng\nlou\nmo\nmi\nmai\nao\nzhe\nzhu\nhuang\nfan\ndeng\ntong\n"},
    {0x4BB7, "du\nwo\nwei\nji\nchi\nlin\nbiao\nlong\njian\nnie\nluo\nshen\n"},
    {0x4BC4, "gua\nnie\nyi\nku\nwan\nwa\nqia\nbo\nkao\nling\ngan\ngua\nhai\nkuang\nheng\nkui\nze\nting\nlang\nbi\n"
     "huan\npo\nyao\nwan\nti\nsui\nkua\ndui\nao\njian\nmo\nkui\nkuai\nan\nma\nqing\nqiao\n"},
    {0x4BEA, "kao\nhao\nduo\nxian\nnai\nsuo\njie\npi\npa\nsong\nchang\nnie\nman\nsong\nci\nxian\nkuo\n"},
    {0x4BFC, "di\npou\ntiao\nzu\nwo\nfei\ncai\npeng\nsai\n"},
    {0x4C06, "rou\nqi\ncuo\npan\nbo\nman\nzong\nci\nkui\nji\nlan\n"},
    {0x4C12, "meng\nmian\npan\nlu\nzuan\njiu\nliu\nyi\nwen\nli\nli\nzeng\nzhu\nhun\nshen\nchi\nxing\nwang\ndong\nhuo\n"
     "pi\nhu\nmei\nche\nmei\nchao\nju\nnou\n"},
    {0x4C2F, "yi\nru\nling\nya\n"},
    {0x4C34, "qi\nzi\n"},
    {0x4C37, "bang\ngong\nze\njie\nyu\nqin\nbei\nba\ntuo\nyang\nqiao\nyou\nzhi\njie\nmo\nsheng\nshan\nqi\nshan\nmi\n"
     "gong\nyi\ngeng\ngeng\ntou\nfu\nxue\nye\nting\ntiao\nmou\nliu\ncan\nli\nshu\nlu\nhuo\ncuo\npai\nliu\nju\n"
     "zhan\nju\nzheng\nzu\nxian\nzhi\n"},
    {0x4C68, "la\n"},
    {0x4C6B, "la\nxu\ngeng\ne\nmu\nzhong\nti\nyuan\nzhan\ngeng\nweng\nlang\nyu\nsou\nzha\nhai\nhua\nzhan\nchang\nlou\n"
     "chan\nzhi\nwei\nxuan\nzao\nmin\ngui\nsu\n"},
    {0x4C89, "si\nduo\ncen\nkuan\nteng\nnei\nlao\nlu\nyi\nxie\nyan\nqing\npu\nchou\nxian\nguan\njie\nlai\nmeng\nye\n"
     "chang\nli\nyin\nchun\nqiu\nteng\nyu\n"},
    {0x4CA6, "dai\ndu\nhong\n"},
    {0x4CAA, "xi\n"},
    {0x4CAC, "qi\n"},
    {0x4CAE, "yuan\nji\nyun\nfang\ngong\nhang\nzhen\nque\n"},
    {0x4CB8, "jie\npi\ngan\nxuan\nsheng\nshi\nqiao\nci\ndie\nbo\ndiao\nwan\nci\nzhi\nbai\nwu\nbao\ndan\nba\ntong\n"},
    {0x4CCD, "gong\njiu\ngui\nci\nyou\nyuan\nlao\nju\nfu\nnie\ne\ne\nxing\nkan\nyan\ntu\npou\nbeng\nming\nshui\nyan\n"
     "qi\nyuan\nbie\n"},
    {0x4CE6, "xuan\nhou\nhuang\nyao\njuan\nkui\ne\nji\nmo\nchong\nbao\nwu\nzhen\nxu\nta\nchi\nxi\ncong\nma\nkou\nyan\n"
     "can\n"},
    {0x4CFD, "he\ndeng\nran\ntong\nyu\nxiang\nnao\nshun\nfen\npu\nling\nao\nhuan\nyi\nhuan\nmeng\nying\nlei\nyan\n"
     "bao\ndie\nling\nshi\njiao\nlie\njing\nju\nti\npi\ngang\nxiao\nwai\nchuai\ndi\nhuan\nyao\nli\nmi\nhu\n"
     "sheng\njia\nyin\nwei\n"},
    {0x4D29, "piao\nlu\nling\nyi\ncai\nshan\nhu\nshu\ntuo\nmo\nhua\ntie\nbing\npeng\nhun\nfu\nguo\nbu\nli\nchan\npi\n"
     "cuo\nmeng\nsuo\nqiang\nzhi\nkuang\nbi\nao\nmeng\nxian\nku\ntou\ntuan\nwei\nxian\n"},
    {0x4D4E, "tuan\nlao\nchan\nni\nni\nli\ndong\nju\nqian\nbo\nshai\nzha\ntao\nqian\nnong\nyi\njing\ngan\ndi\njian\n"
     "mei\nda\njian\nyu\nxie\nzai\nmang\nli\ngun\nxun\nta\nzhe\nyang\ntuan\nshang\nxi\nqiao\nwei\nying\nchua\n"
     "qu\nwa\n"},
    {0x4D79, "zhi\nting\ngu\nshang\nca\nfu\ntie\nta\nta\nzhuo\nhan\nping\nhe\nzhui\nzhou\nbo\nliu\nnu\nxi\npao\ndi\n"
     "he\nti\nwai\nti\nqi\nji\nchi\nba\njin\nke\nli\nju\nqu\nla\ngu\nqia\nqi\nxian\njian\nshi\njian\nai\nhua\n"
     "zha\nze\nyao\nzhan\nji\ncha\nyan\njian\n"},
    {0x4DAE, "yan\n"},
    {0x4DB0, "jiao\ntong\nnan\nyue\n"},
    {0x4DB5, "chi\n"},
    {0x4DB8, "yao\n"},
    {0x4E00, "yi\nding\nkao\nqi\nshang\nxia\nhan\nwan\nzhang\nsan\nshang\nxia\nji\nbu\nyu\nmian\ngai\nchou\nchou\n"
     "zhuan\nqie\npi\nshi\nshi\nqiu\nbing\nye\ncong\ndong\nsi\ncheng\ndiu\nqiu\nliang\ndiu\nyou\nliang\nyan\n"
     "bing\nsang\ngun\njiu\nge\nya\nqiang\nzhong\nji\njie\nfeng\nguan\nchuan\nchan\nlin\nzhuo\nzhu\nba\nwan\n"
     "dan\nwei\nzhu\njing\nli\nju\npie\nfu\nyi\nyi\nnai\nwu\njiu\njiu\ntuo\nme\nyi\nyi\nzhi\nwu\nzha\nhu\nfa\n"
     "le\nyin\nping\npang\nqiao\nhu\nguai\ncheng\ncheng\nyi\nyin\nya\nmie\njiu\nqi\nye\nxi\nxiang\ngai\njiu\n"
     "xia\nhu\nshu\ndou\nshi\nji\nnang\njia\nju\nshi\nmao\nhu\nmai\nluan\nzi\nru\nxue\nyan\nfu\nsha\nna\ngan\n"
     "suo\nyu\ncui\nzhe\nqian\nzhi\ngui\ngan\nluan\nlin\nyi\njue\nle\nma\nyu\nzheng\nshi\nshi\ner\nchu\nyu\n"
     "kui\nyu\nyun\nhu\nqi\nwu\njing\nsi\nsui\ngen\ngen\nya\nxie\nya\nqi\nya\nji\ntou\nwang\nkang\nda\njiao\n"
     "hai\nyi\nchan\nheng\nmu\nye\nxiang\njing\nting\nliang\nxiang\njing\nye\nqin\nbo\nyou\nxie\ndan\nlian\n"
     "duo\nmen\nren\nren\nji\nji\nwang\nyi\nshen\nren\nle\nding\nze\njin\npu\nchou\nba\nzhang\njin\njie\n"
     "bing\nreng\ncong\nfo\nsan\nlun\nbing\ncang\nzi\nshi\nta\nzhang\nfu\nxian\nxian\ntuo\nhong\ntong\nren\n"
     "qian\ngan\nge\nbo\ndai\nling\nyi\nchao\nchang\nsa\nchang\nyi\nmu\nmen\nren\nfan\nchao\nyang\nqian\n"
     "zhong\npi\nwo\nwu\njian\njia\nyao\nfeng\ncang\nren\nwang\nfen\ndi\nfang\nzhong\nqi\npei\nyu\ndiao\ndun\n"
     "wu\nyi\nxin\nkang\nyi\nji\nai\nwu\nji\nfu\nfa\nxiu\njin\npi\ndan\nfu\ntang\nzhong\nyou\nhuo\nhui\nyu\n"
     "cui\nyun\nsan\nwei\nchuan\nche\nya\nxian\nshang\nchang\nlun\ncang\nxun\nxin\nwei\nzhu\nze\nxian\nnu\n"
     "bo\ngu\nni\nni\nxie\nban\nxu\nling\nzhou\nshen\nqu\nci\nbeng\nshi\njia\npi\nyi\nsi\nyi\nzheng\ndian\n"
     "han\nmai\ndan\nzhu\nbu\nqu\nbi\nzhao\nci\nwei\ndi\nzhu\nzuo\nyou\nyang\nti\nzhan\nhe\nbi\ntuo\nshe\nyu\n"
     "yi\nfu\nzuo\ngou\nning\ntong\nni\nxian\nqu\nyong\nwa\nqian\nshi\nka\nbao\npei\nhui\nhe\nlao\nxiang\nge\n"
     "yang\nbai\nfa\nming\njia\ner\nbing\nji\nhen\nhuo\ngui\nquan\ntiao\njiao\nci\nyi\nshi\nxing\nshen\ntuo\n"
     "kan\nzhi\ngai\nlai\nyi\nchi\nkua\nguang\nli\nyin\nshi\nmi\nzhu\nxu\nyou\nan\nlu\nmou\ner\nlun\ndong\n"
     "cha\nchi\nxun\ngong\nzhou\nyi\nru\ncun\nxia\nsi\ndai\nlu\nta\njiao\nzhen\nce\nqiao\nkuai\nchai\nning\n"
     "nong\njin\nwu\nhou\njiong\ncheng\nzhen\nzuo\nchou\nqin\nlu\nju\nshu\nting\nshen\ntui\nbo\nnan\nxiao\n"
     "bian\ntui\nyu\nxi\ncu\ne\nqiu\nxu\nguang\nku\nwu\njun\nyi\nfu\nliang\nzu\nqiao\nli\nyong\nhun\njing\n"
     "qian\nsan\npei\nsu\nfu\nxi\nli\nfu\nping\nbao\nyu\nqi\nxia\nxin\nxiu\nyu\ndi\nche\nchou\nzhi\nyan\nlia\n"
     "li\nlai\nsi\njian\nxiu\nfu\nhuo\nju\nxiao\npai\njian\nbiao\nchu\nfei\nfeng\nya\nan\nbei\nyu\nxin\nbi\n"
     "hu\nchang\nzhi\nbing\njiu\nyao\ncui\nlia\nwan\nlai\ncang\nzong\nge\nguan\nbei\ntian\nshu\nshu\nmen\n"
     "dao\ntan\njue\nchui\nxing\npeng\ntang\nhou\nyi\nqi\nti\ngan\njing\njie\nsui\nchang\njie\nfang\nzhi\n"
     "kong\njuan\nzong\nju\nqian\nni\nlun\nzhuo\nwo\nluo\nsong\nleng\nhun\ndong\nzi\nben\nwu\nju\nnai\ncai\n"
     "jian\nzhai\nye\nzhi\nsha\nqing\nning\nying\ncheng\nqian\nyan\nruan\nzhong\nchun\njia\nji\nwei\nyu\n"
     "bing\nruo\nti\nwei\npian\nyan\nfeng\ntang\nwo\ne\nxie\nche\nsheng\nkan\ndi\nzuo\ncha\nting\nbei\nxie\n"
     "huang\nyao\nzhan\nchou\nyan\nyou\njian\nxu\nzha\nci\nfu\nbi\nzhi\nzong\nmian\nji\nyi\nxie\nxun\ncai\n"
     "duan\nce\nzhen\nou\ntou\ntou\nbei\nza\nlou\njie\nwei\nfen\nchang\ngui\nsou\nzhi\nsu\nxia\nfu\nyuan\n"
     "rong\nli\nnu\nyun\njiang\nma\nbang\ndian\ntang\nhao\njie\nxi\nshan\nqian\njue\ncang\nchu\nsan\nbei\n"
     "xiao\nyong\nyao\ntan\nsuo\nyang\nfa\nbing\njia\ndai\nzai\ntang\ngu\nbin\nchu\nnuo\ncan\nlei\ncui\nyong\n"
     "zao\nzong\nbeng\nsong\nao\nchuan\nyu\nzhai\nzu\nshang\nchuang\njing\nchi\nsha\nhan\nzhang\nqing\nyan\n"
     "di\nxie\nlou\nbei\npiao\njin\nlian\nlu\nman\nqian\nxian\ntan\nying\ndong\nzhuan\nxiang\nshan\nqiao\n"
     "jiong\ntui\nzun\npu\nxi\nlao\nchang\nguang\nliao\nqi\ncheng\nchan\nwei\nji\nbo\nhui\nchuan\ntie\ndan\n"
     "jiao\njiu\nseng\nfen\nxian\nju\ne\njiao\njian\ntong\nlin\nbo\ngu\nxian\nsu\nxian\njiang\nmin\nye\njin\n"
     "jia\nqiao\npi\nfeng\nzhou\nai\nsai\nyi\njun\nnong\nchan\nyi\ndang\njing\nxuan\nkuai\njian\nchu\ndan\n"
     "jiao\nsha\nzai\ncan\nbin\nan\nru\ntai\nchou\nchai\nlan\nni\njin\nqian\nmeng\nwu\nning\nqiong\nni\n"
     "chang\nlie\nlei\nlu\nkuang\nbao\nyu\nbiao\nzan\nzhi\nsi\nyou\nhao\nqing\nchen\nli\nteng\nwei\nlong\n"
     "chu\nchan\nrang\nshu\nhui\nli\nluo\nzan\nnuo\ntang\nyan\nlei\nnang\ner\nwu\nyun\nzan\nyuan\nxiong\n"
     "chong\nzhao\nxiong\nxian\nguang\ndui\nke\ndui\nmian\ntu\nchang\ner\ndui\ner\njin\ntu\nsi\nyan\nyan\n"
     "shi\n"},
    {0x515A, "dang\nqian\ndou\nfen\nmao\nshen\ndou\n"},
    {0x5162, "jing\nli\nhuang\nru\nwang\nnei\nquan\nliang\nyu\nba\ngong\nliu\nxi\nhan\nlan\ngong\ntian\nguan\nxing\n"
     "bing\nqi\nju\ndian\nzi\nfen\nyang\njian\nshou\nji\nyi\nji\nchan\njiong\nmao\nran\nnei\nyuan\nmao\ngang\n"
     "ran\nce\njiong\nce\nzai\ngua\njiong\nmao\nzhou\nmao\ngou\nxu\nmian\nmi\nrong\nyin\nxie\nkan\njun\nnong\n"
     "yi\nmi\nshi\nguan\nmeng\nzhong\nju\nyuan\nming\nkou\nlin\nfu\nxie\nmi\nbing\ndong\ntai\ngang\nfeng\n"
     "bing\nhu\nchong\njue\nhu\nkuang\nye\nleng\npan\nfu\nmin\ndong\nxian\nlie\nqia\njian\njing\nsou\nmei\n"
     "tu\nqi\ngu\nzhun\nsong\njing\nliang\nqing\ndiao\nling\ndong\ngan\njian\nyin\ncou\nai\nli\nchuang\nming\n"
     "zhun\ncui\nsi\nduo\njin\nlin\nlin\nning\nxi\ndu\nji\nfan\nfan\nfan\nfeng\nju\nchu\nzheng\nfeng\nmu\n"
     "zhi\nfu\nfeng\nping\nfeng\nkai\nhuang\nkai\ngan\ndeng\nping\nqian\nxiong\nkuai\ntu\nao\nchu\nji\ndang\n"
     "han\nhan\nzao\ndao\ndiao\ndao\nren\nren\nchuang\nfen\nqie\nyi\nji\nkan\nqian\ncun\nchu\nwen\nji\ndan\n"
     "xing\nhua\nwan\njue\nli\nyue\nlie\nliu\nze\ngang\nchuang\nfu\nchu\nqu\ndiao\nshan\nmin\nling\nzhong\n"
     "pan\nbie\njie\njie\npao\nli\nshan\nbie\nchan\njing\ngua\ngeng\ndao\nchuang\nkui\nku\nduo\ner\nzhi\n"
     "shua\nquan\nsha\nci\nke\njie\ngui\nci\ngui\nkai\nduo\nji\nti\njing\nlou\nluo\nze\nyuan\ncuo\nxue\nkei\n"
     "la\nqian\nsha\nchuang\ngua\njian\ncuo\nli\nti\nfei\npou\nchan\nqi\nchuang\nzi\ngang\nwan\nbo\nji\nduo\n"
     "qing\nshan\ndu\njian\nji\nbo\nyan\nju\nhuo\nsheng\njian\nduo\nduan\nwu\ngua\nfu\nsheng\njian\nge\nda\n"
     "kai\nchuang\nchuan\nchan\ntuan\nlu\nli\npeng\nshan\npiao\nkou\njiao\ngua\nqiao\njue\nhua\nzha\nzhuo\n"
     "lian\nju\npi\nliu\ngui\njiao\ngui\njian\njian\ntang\nhuo\nji\njian\nyi\njian\nzhi\nchan\njian\nmo\nli\n"
     "zhu\nli\nya\nquan\nban\ngong\njia\nwu\nmai\nlie\njin\nkeng\nxie\nzhi\ndong\nzhu\nnu\njie\nqu\nshao\nyi\n"
     "zhu\nmo\nli\njin\nlao\nlao\njuan\nkou\nyang\nwa\nxiao\nmou\nkuang\njie\nlie\nhe\nshi\nke\njin\ngao\nbo\n"
     "min\nchi\nlang\nyong\nyong\nmian\nke\nxun\njuan\nqing\nlu\nbu\nmeng\nchi\nlei\nkai\nmian\ndong\nxu\nxu\n"
     "kan\nwu\nyi\nxun\nweng\nsheng\nlao\nmu\nlu\npiao\nshi\nji\nqin\njiang\nchao\nquan\nxiang\nyi\njue\nfan\n"
     "juan\ntong\nju\ndan\nxie\nmai\nxun\nxun\nlu\nli\nche\nrang\nquan\nbao\nshao\nyun\njiu\nbao\ngou\nwu\n"
     "yun\nwen\nxiong\ngai\ngai\nbao\ncong\nyi\nxiong\npeng\nju\ntao\nge\npu\ne\npao\nfu\ngong\nda\njiu\n"
     "gong\nbi\nhua\nbei\nnao\nshi\nfang\njiu\nyi\nza\njiang\nkang\njiang\nkuang\nhu\nxia\nqu\nfan\ngui\nqie\n"
     "zang\nkuang\nfei\nhu\nyu\ngui\nkui\nhui\ndan\ngui\nlian\nlian\nsuan\ndu\njiu\njue\nxi\npi\nqu\nyi\nke\n"
     "yan\nbian\nni\nqu\nshi\nxun\nqian\nnian\nsa\nzu\nsheng\nwu\nhui\nban\nshi\nxi\nwan\nhua\nxie\nwan\nbei\n"
     "zu\nzhuo\nxie\ndan\nmai\nnan\ndan\nji\nbo\nshuai\nbo\nkuang\nbian\nbu\nzhan\nka\nlu\nyou\nlu\nxi\ngua\n"
     "wo\nxie\njie\njie\nwei\nang\nqiong\nzhi\nmao\nyin\nwei\nshao\nji\nque\nluan\nchi\njuan\nxie\nxu\njin\n"
     "que\nwu\nji\ne\nqing\nxi\nsan\nchang\nwei\ne\nting\nli\nzhe\nhan\nli\nya\nya\nyan\nshe\ndi\nzha\npang\n"
     "ya\nqie\nya\nzhi\nce\npang\nti\nli\nshe\nhou\nting\nzui\ncuo\nfei\nyuan\nce\nyuan\nxiang\nyan\nli\njue\n"
     "sha\ndian\nchu\njiu\njin\nao\ngui\nyan\nsi\nli\nchang\nlan\nli\nyan\nyan\nyuan\nsi\ngong\nlin\nrou\nqu\n"
     "qu\ner\nlei\ndu\nxian\nzhuan\nsan\ncan\ncan\ncan\ncan\nai\ndai\nyou\ncha\nji\nyou\nshuang\nfan\nshou\n"
     "guai\nba\nfa\nruo\nshi\nshu\nzhuo\nqu\nshou\nbian\nxu\nxia\npan\nsou\nji\nwei\nsou\ndie\nrui\ncong\n"
     "kou\ngu\nju\nling\ngua\ndao\nkou\nzhi\njiao\nzhao\nba\nding\nke\ntai\nchi\nshi\nyou\nqiu\npo\nye\nhao\n"
     "si\ntan\nchi\nle\ndiao\nji\nliao\nhong\nmie\nxu\nmang\nchi\nge\nxuan\nyao\nzi\nhe\nji\ndiao\ncun\ntong\n"
     "ming\nhou\nli\ntu\nxiang\nzha\nxia\nye\nlu\nya\nma\nou\nhuo\nyi\njun\nchou\nlin\ntun\nyin\nfei\nbi\n"
     "qin\nqin\njie\nbu\nfou\nba\ndun\nfen\ne\nhan\nting\nkeng\nshun\nqi\nhong\nzhi\nyin\nwu\nwu\nchao\nna\n"
     "xue\nxi\nchui\ndou\nwen\nhou\nhong\nwu\ngao\nya\njun\nlu\ne\nge\nmei\ndai\nqi\ncheng\nwu\ngao\nfu\n"
     "jiao\nhong\nchi\nsheng\nna\ntun\nfu\nyi\ndai\nou\nli\nbei\nyuan\nguo\nwen\nqiang\nwu\ne\nshi\njuan\n"
     "pen\nwen\nne\nm\nling\nran\nyou\ndi\nzhou\nshi\nzhou\ntie\nxi\nyi\nqi\nping\nzi\ngu\nci\nwei\nxu\nhe\n"
     "nao\nga\npei\nyi\nxiao\nshen\nhu\nming\nda\nqu\nju\nhan\nza\ntuo\nduo\npou\npao\nbie\nfu\nyang\nhe\nza\n"
     "he\nhai\njiu\nyong\nfu\nda\nzhou\nwa\nka\ngu\nka\nzuo\nbu\nlong\ndong\nning\nta\nsi\nxian\nhuo\nqi\ner\n"
     "e\nguang\nzha\nxi\nyi\nlie\nzi\nmie\nmi\nzhi\nyao\nji\nzhou\nge\nshu\nzan\nxiao\nhai\nhui\nkua\nhuai\n"
     "tao\nxian\ne\nxuan\nxiu\nguo\nyan\nlao\nyi\nai\npin\nshen\ntong\nhong\nxiong\nduo\nwa\nha\nzai\nyou\n"
     "die\npai\nxiang\nai\ngen\nkuang\nya\nda\nxiao\nbi\nhui\nnian\nhua\nxing\nkuai\nduo\nfen\nji\nnong\nmou\n"
     "yo\nhao\nyuan\nlong\npou\nmang\nge\no\nchi\nshao\nli\nna\nzu\nhe\nku\nxiao\nxian\nlao\nbo\nzhe\nzha\n"
     "liang\nba\nmie\nlie\nsui\nfu\nbu\nhan\nheng\ngeng\nshuo\nge\nyou\nyan\ngu\ngu\nbei\nhan\nsuo\nchun\nyi\n"
     "ai\njia\ntu\nxian\nwan\nli\nxi\ntang\nzuo\nqiu\nche\nwu\nzao\nya\ndou\nqi\ndi\nqin\nma\nmo\ngong\ndou\n"
     "qu\nlao\nliang\nsuo\nzao\nhuan\nlang\nsha\nji\nzu\nwo\nfeng\njin\nhu\nqi\nshou\nwei\nshua\nchang\ner\n"
     "li\nqiang\nan\nze\nyo\nnian\nyu\ntian\nlai\nsha\nxi\ntuo\nhu\nai\nzhao\nnou\nken\nzhuo\nzhuo\nshang\n"
     "di\nheng\nlin\na\ncai\nxiang\ntun\nwu\nwen\ncui\nsha\ngu\nqi\nqi\ntao\ndan\ndan\nye\nzi\nbi\ncui\n"
     "chuai\nhe\nya\nqi\nzhe\nfei\nliang\nxian\npi\nsha\nla\nze\nying\ngua\npa\nzhe\nse\nzhuan\nnie\nguo\n"
     "luo\nyan\ndi\nquan\nchan\nbo\nding\nlang\nxiao\nju\ntang\nchi\nti\nan\njiu\ndan\nka\nyong\nwei\nnan\n"
     "shan\nyu\nzhe\nla\njie\nhou\nhan\ndie\nzhou\nchai\nwai\nnuo\nyu\nyin\nza\nyao\no\nmian\nhu\nyun\nchuan\n"
     "hui\nhuan\nhuan\nxi\nhe\nji\nkui\nzhong\nwei\nsha\nxu\nhuang\nduo\nnie\nxuan\nliang\nyu\nsang\nchi\n"
     "qiao\nyan\ndan\npen\ncan\nli\nyo\nzha\nwei\nmiao\nying\npen\nbu\nkui\nxi\nyu\njie\nlou\nku\nzao\nhu\n"
     "ti\nyao\nhe\na\nxiu\nqiang\nse\nyong\nsu\nhong\nxie\nai\nsuo\nma\ncha\nhai\nke\nda\nsang\nchen\nru\n"
     "sou\nwa\nji\npang\nwu\nqian\nshi\nge\nzi\njie\nlao\nweng\nwa\nsi\nchi\nhao\nsuo\n"},
    {0x55E8, "hai\nsuo\nqin\nnie\nhe\nzhi\nsai\nn\nge\nna\ndie\nai\nqiang\ntong\nbi\nao\nao\nlian\nzui\nzhe\nmo\nsou\n"
     "sou\ntan\ndi\nqi\njiao\nchong\njiao\nkai\ntan\nshan\ncao\njia\nai\nxiao\npiao\nlou\nga\ngu\nxiao\nhu\n"
     "hui\nguo\nou\nxian\nze\nchang\nxu\npo\nde\nma\nma\nhu\nlei\ndu\nga\ntang\nye\nbeng\nying\nsai\njiao\n"
     "mi\nxiao\nhua\nmai\nran\nchuai\npeng\nlao\nxiao\nji\nzhu\nchao\nkui\nzui\nxiao\nsi\nhao\nfu\nliao\n"
     "qiao\nxi\nchu\nchan\ndan\nhei\nxun\ne\nzun\nfan\nchi\nhui\nzan\nchuang\ncu\ndan\nyu\ntun\nceng\njiao\n"
     "ye\nxi\nqi\nhao\nlian\nxu\ndeng\nhui\nyin\npu\njue\nqin\nxun\nnie\nlu\nsi\nyan\nying\nda\nzhan\no\n"
     "zhou\njin\nnong\nhui\nxie\nqi\ne\nzao\nyi\nshi\njiao\nyuan\nai\nyong\njue\nkuai\nyu\npen\ndao\nga\nhm\n"
     "dun\ndang\nxin\nsai\npi\npi\nyin\nzui\nning\ndi\nlan\nta\nhuo\nru\nhao\nxia\nye\nduo\npi\nchou\nji\n"
     "jin\nhao\nti\nchang\nxun\nme\nca\nti\nlu\nhui\nbo\nyou\nnie\nyin\nhu\nme\nhong\nzhe\nli\nliu\nhai\n"
     "nang\nxiao\nmo\nyan\nli\nlu\nlong\nmo\ndan\nchen\npin\npi\nxiang\nhuo\nmo\nxi\nduo\nku\nyan\nchan\n"
     "ying\nrang\ndian\nla\nta\nxiao\njue\nchuo\nhuan\nhuo\nzhuan\nnie\nxiao\nca\nli\nchan\nchai\nli\nyi\n"
     "luo\nnang\nza\nsu\nxi\nzen\njian\nza\nzhu\nlan\nnie\nnang\nlan\nlo\nwei\nhui\nyin\nqiu\nsi\nnin\njian\n"
     "hui\nxin\nyin\nnan\ntuan\ntuan\ndun\nkang\nyuan\njiong\npian\nyun\ncong\nhu\nhui\nyuan\ne\nguo\nkun\n"
     "cong\ntong\ntu\nwei\nlun\nguo\nqun\nri\nling\ngu\nguo\ntai\nguo\ntu\nyou\nguo\nyin\nhun\npu\nyu\nhan\n"
     "yuan\nlun\nquan\nyu\nqing\nguo\nchuan\nwei\nyuan\nquan\nku\npu\nyuan\nyuan\nya\ntu\ntu\ntu\ntuan\nlue\n"
     "hui\nyi\nhuan\nluan\nluan\ntu\nya\ntu\nting\nsheng\npu\nlu\nkuai\nya\nzai\nwei\nge\nyu\nwu\ngui\npi\n"
     "yi\nde\nqian\nqian\nzhen\nzhuo\ndang\nqia\nxia\nshan\nkuang\nchang\nqi\nnie\nmo\nji\njia\nzhi\nzhi\n"
     "ban\nxun\nyi\nqin\nmei\njun\nrong\ntun\nfang\nben\nben\ntan\nkan\nhuai\nzuo\nkeng\nbi\njing\ndi\njing\n"
     "ji\nkuai\ndi\njing\njian\ntan\nli\nba\nwu\nfen\nzhui\npo\nban\ntang\nkun\nqu\ntan\nzhi\ntuo\ngan\nping\n"
     "dian\ngua\nni\ntai\npi\njiong\nyang\nfo\nao\nlu\nqiu\nmu\nke\ngou\nxue\nba\nchi\nche\nling\nzhu\nfu\n"
     "hu\nzhi\nchui\nla\nlong\nlong\nlu\nao\ndai\npao\nmin\nxing\ndong\nji\nhe\nlu\nci\nchi\nlei\ngai\nyin\n"
     "hou\ndui\nzhao\nfu\nguang\nyao\nduo\nduo\ngui\ncha\nyang\nyin\nfa\ngou\nyuan\ndie\nxie\nken\nshang\n"
     "shou\ne\nbing\ndian\nhong\nya\nkua\nda\nka\ndang\nkai\nhang\nnao\nan\nxing\nxian\nyuan\nbang\nfu\nba\n"
     "yi\nyin\nhan\nxu\nchui\nqin\ngeng\nai\nbeng\nfang\nque\nyong\njun\njia\ndi\nmai\nlang\njuan\ncheng\n"
     "shan\njin\nzhe\nlie\nlie\nbu\ncheng\nhua\nbu\nshi\nxun\nguo\njiong\nye\nnian\ndi\nyu\nbu\nya\nquan\n"
     "sui\npi\nqing\nwan\nju\nlun\nzheng\nkong\nchong\ndong\ndai\ntan\nan\ncai\nchu\nbeng\nkan\nzhi\nduo\nyi\n"
     "zhi\nyi\npei\nji\nzhun\nqi\nsao\nju\nni\nku\nke\ntang\nkun\nni\njian\ndui\njin\ngang\nyu\ne\npeng\ngu\n"
     "tu\nleng\nfang\nya\nqian\nkun\nan\nshen\nduo\nnao\ntu\ncheng\nyin\nhun\nbi\nlian\nguo\ndie\nzhuan\nhou\n"
     "bao\nbao\nyu\ndi\nmao\njie\nruan\nye\ngeng\nkan\nzong\nyu\nhuang\ne\nyao\nyan\nbao\nci\nmei\nchang\ndu\n"
     "tuo\nyin\nfeng\nzhong\njie\njin\nheng\ngang\nchun\njian\nping\nlei\nxiang\nhuang\nleng\nduan\nwan\n"
     "xuan\nji\nji\nkuai\nying\nta\ncheng\nyong\nkai\nsu\nsu\nshi\nmi\nta\nweng\ncheng\ntu\ntang\nque\nzhong\n"
     "li\nzhong\nbang\nsai\nzang\ndui\ntian\nwu\nzheng\nxun\nge\nzhen\nai\ngong\nyan\nkan\ntian\nyuan\nwen\n"
     "xie\nliu\nhai\nlang\nchang\npeng\nbeng\nchen\nlu\nlu\nou\nqian\nmei\nmo\nzhuan\nshuang\nshu\nlou\nchi\n"
     "man\nbiao\njing\nce\nshu\nzhi\nzhang\nkan\nyong\ndian\nchen\nzhi\nxi\nguo\nqiang\njin\ndi\nshang\nmu\n"
     "cui\nyan\nta\nzeng\nqian\nqiang\nliang\nwei\nzhui\nqiao\nzeng\nxu\nshan\nshan\nba\npu\nkuai\ndong\nfan\n"
     "que\nmo\ndun\ndun\nzun\ndi\nsheng\nduo\nduo\ntan\ndeng\nmu\nfen\nhuang\ntan\nda\nye\nzhu\njian\nao\n"
     "qiang\nji\nqiao\nken\nyi\npi\nbi\ndian\njiang\nye\nyong\nxue\ntan\nlan\nju\nhuai\ndang\nrang\nqian\n"
     "xun\nxian\nxi\nhe\nai\nya\ndao\nhao\nruan\njin\nlei\nkuang\nlu\nyan\ntan\nwei\nhuai\nlong\nlong\nrui\n"
     "li\nlin\nrang\nchan\nxun\nyan\nlei\nba\nwan\nshi\nren\nsan\nzhuang\nzhuang\nsheng\nyi\nmai\nke\nzhu\n"
     "zhuang\nhu\nhu\nkun\nyi\nhu\nxu\nkun\nshou\nmang\nzun\nshou\nyi\nzhi\ngu\nchu\njiang\nfeng\nbei\nzhai\n"
     "bian\nsui\nqun\nling\nfu\ncuo\nxia\nxiong\nxie\nnao\nxia\nkui\nxi\nwai\nyuan\nmao\nsu\nduo\nduo\nye\n"
     "qing\nwai\ngou\ngou\nqi\nmeng\nmeng\nyin\nhuo\nchen\nda\nze\ntian\ntai\nfu\nguai\nyao\nyang\nhang\ngao\n"
     "shi\ntao\ntai\ntou\nyan\nbi\nyi\nkua\njia\nduo\nhua\nkuang\nyun\njia\nba\nen\nlian\nhuan\ndi\nyan\npao\n"
     "juan\nqi\nnai\nfeng\nxie\nfen\ndian\nquan\nkui\nzou\nhuan\nqi\nkai\nzha\nben\nyi\njiang\ntao\nzang\n"
     "ben\nxi\nhuang\nfei\ndiao\nxun\nbeng\ndian\nao\nshe\nweng\nha\nao\nwu\nao\njiang\nlian\nduo\nyun\n"
     "jiang\nshi\nfen\nhuo\nbi\nluan\nduo\nnu\nnu\nding\nnai\nqian\njian\nta\njiu\nnuan\ncha\nhao\nxian\nfan\n"
     "ji\nshuo\nru\nfei\nwang\nhong\nzhuang\nfu\nma\ndan\nren\nfu\njing\nyan\nhai\nwen\nzhong\npa\ndu\nji\n"
     "keng\nzhong\nyao\njin\nyun\nmiao\nfou\nchi\nyue\nzhuang\nniu\nyan\nna\nxin\nfen\nbi\nyu\ntuo\nfeng\n"
     "wan\nfang\nwu\nyu\ngui\ndu\nba\nni\nzhou\nzhuo\nzhao\nda\nnai\nyuan\ntou\nxian\nzhi\ne\nmei\nmo\nqi\n"
     "bi\nshen\nqie\ne\nhe\nxu\nfa\nzheng\nmin\nban\nmu\nfu\nling\nzi\nzi\nshi\nran\nshan\nyang\nman\njie\n"
     "gu\nsi\nxing\nwei\nzi\nju\nshan\npin\nren\nyao\ndong\njiang\nshu\nji\ngai\nxiang\nhua\njuan\njiao\ngou\n"
     "lao\njian\njian\nyi\nnian\nzhi\nji\nji\nxian\nheng\nguang\njun\nkua\nyan\nming\nlie\npei\ne\nyou\nyan\n"
     "cha\nshen\nyin\nshi\ngui\nquan\nzi\nsong\nwei\nhong\nwa\nlou\nya\nrao\njiao\nluan\nping\nxian\nshao\n"
     "li\ncheng\nxie\nmang\nfu\nsuo\nmei\nwei\nke\nchuo\nchuo\nting\nniang\nxing\nnan\nyu\nna\npou\nnei\n"
     "juan\nshen\nzhi\nhan\ndi\nzhuang\ne\npin\ntui\nxian\nmian\nwu\nyan\nwu\nai\nyan\nyu\nsi\nyu\nwa\nli\n"
     "xian\nju\nqu\nzhui\nqi\nxian\nzhuo\ndong\nchang\nlu\nai\ne\ne\nlou\nmian\ncong\npou\nju\npo\ncai\nling\n"
     "wan\nbiao\nxiao\nshu\nqi\nhui\nfan\nwo\nrui\ntan\nfei\nfei\njie\ntian\nni\nquan\njing\nhun\njing\nqian\n"
     "dian\nxing\nhu\nwan\nlai\nbi\nyin\nchou\nnao\nfu\njing\nlun\nan\nlan\nkun\nyin\nya\nju\nli\ndian\nxian\n"
     "hua\nhua\nying\nchan\nshen\nting\ndang\nyao\nwu\nnan\nchuo\njia\ntou\nxu\nyu\nwei\ndi\nrou\nmei\ndan\n"
     "ruan\nqin\nhui\nwo\nqian\nchun\nmiao\nfu\njie\nduan\nyi\nzhong\nmei\nhuang\nmian\nan\nying\nxuan\njie\n"
     "wei\nmei\nyuan\nzheng\nqiu\nshi\nxie\ntuo\nlian\nmao\nran\nsi\npian\nwei\nwa\ncu\nhu\nao\njie\nbao\nxu\n"
     "tou\ngui\nchu\nyao\npi\nxi\nyuan\nying\nrong\nru\nchi\nliu\nmei\npan\nao\nma\ngou\nkui\nqin\njia\nsao\n"
     "zhen\nyuan\njie\nrong\nming\nying\nji\nsu\nniao\nxian\ntao\npang\nlang\nnao\nbao\nai\npi\npin\nyi\n"
     "piao\nyu\nlei\nxuan\nman\nyi\nzhang\nkang\nyong\nni\nli\ndi\ngui\nyan\njin\nzhuan\nchang\nze\nhan\nnen\n"
     "lao\nmo\nzhe\nhu\nhu\nao\nnen\nqiang\nma\npie\ngu\nwu\nqiao\ntuo\nzhan\nmiao\nxian\nxian\nmo\nliao\n"
     "lian\nhua\ngui\ndeng\nzhi\nxu\nyi\nhua\nxi\nkui\nrao\nxi\nyan\nchan\njiao\nmei\nfan\nfan\nxian\nyi\n"
     "hui\njiao\nfu\nshi\nbi\nshan\nsui\nqiang\nlian\nhuan\nxin\nniao\ndong\nyi\ncan\nai\nniang\nning\nma\n"
     "tiao\nchou\njin\nci\nyu\npin\nrong\nru\nnai\nyan\ntai\nying\nqian\nniao\nyue\nying\nmian\nbi\nma\nshen\n"
     "xing\nni\ndu\nliu\nyuan\nlan\nyan\nshuang\nling\njiao\nniang\nlan\nqian\nying\nshuang\nhui\nquan\nmi\n"
     "li\nluan\nyan\nzhu\nlan\nzi\njie\njue\njue\nkong\nyun\nma\nzi\ncun\nsun\nfu\nbei\nzi\nxiao\nxin\nmeng\n"
     "si\ntai\nbao\nji\ngu\nnu\nxue\nyou\nzhuan\nhai\nluan\nsun\nnao\nmie\ncong\nqian\nshu\ncan\nya\nzi\nni\n"
     "fu\nzi\nli\nxue\nbo\nru\nnai\nnie\nnie\nying\nluan\nmian\nning\nrong\nta\ngui\nzhai\nqiong\nyu\nshou\n"
     "an\ntu\nsong\nwan\nrou\nyao\nhong\nyi\njing\nzhun\nmi\nzhu\ndang\nhong\nzong\nguan\nzhou\nding\nwan\n"
     "yi\nbao\nshi\nshi\nchong\nshen\nke\nxuan\nshi\nyou\nhuan\nyi\ntiao\nshi\nxian\ngong\ncheng\nqun\ngong\n"
     "xiao\nzai\nzha\nbao\nhai\nyan\nxiao\njia\nshen\nchen\nrong\nhuang\nmi\nkou\nkuan\nbin\nsu\ncai\nzan\n"
     "ji\nyuan\nji\nyin\nmi\nkou\nqing\nhe\nzhen\njian\nfu\nning\nbing\nhuan\nmei\nqin\nhan\nyu\nshi\nning\n"
     "jin\nning\nzhi\nyu\nbao\nkuan\nning\nqin\nmo\ncha\nju\ngua\nqin\nhu\nwu\nliao\nshi\nning\nzhai\nshen\n"
     "wei\nxie\nkuan\nhui\nliao\njun\nhuan\nyi\nyi\nbao\nqin\nchong\nbao\nfeng\ncun\ndui\nsi\nxun\ndao\nlu\n"
     "dui\nshou\npo\nfeng\nzhuan\nfu\nshe\nke\njiang\njiang\nzhuan\nwei\nzun\nxun\nshu\ndui\ndao\nxiao\njie\n"
     "shao\ner\ner\ner\nga\njian\nshu\nchen\nshang\nshang\nmo\nga\nchang\nliao\nxian\nxian\nkun\nyou\nwang\n"
     "you\nliao\nliao\nyao\nmang\nwang\nwang\nwang\nga\nyao\nduo\nkui\nzhong\njiu\ngan\ngu\ngan\ntui\ngan\n"
     "gan\nshi\nyin\nchi\nkao\nni\njin\nwei\nniao\nju\npi\nceng\nxi\nbi\nju\njie\ntian\nqu\nti\njie\nwu\n"
     "diao\nshi\nshi\nping\nji\nxie\nzhen\nxie\nni\nzhan\nxi\nwei\nman\ne\nlou\nping\nti\nfei\nshu\nxie\ntu\n"
     "lu\nlu\nxi\nceng\nlu\nju\nxie\nju\njue\nliao\njue\nshu\nxi\nche\ntun\nni\nshan\nwa\nxian\nli\ne\nhui\n"
     "hui\nlong\nyi\nqi\nren\nwu\nhan\nshen\nyu\nchu\nsui\nqi\nren\nyue\nban\nyao\nang\nya\nwu\njie\ne\nji\n"
     "qian\nfen\nwan\nqi\ncen\nqian\nqi\ncha\njie\nqu\ngang\nxian\nao\nlan\ndao\nba\nzuo\nzuo\nyang\nju\n"
     "gang\nke\ngou\nxue\npo\nli\ntiao\nqu\nyan\nfu\nxiu\njia\nling\ntuo\npi\nao\ndai\nkuang\nyue\nqu\nhu\n"
     "po\nmin\nan\ntiao\nling\nchi\nping\ndong\nhan\nkui\nxiu\nmao\ntong\nxue\nyi\nbian\nhe\nba\nluo\ne\nfu\n"
     "xun\ndie\nlu\nen\ner\ngai\nquan\ndong\nyi\nmu\nshi\nan\nwei\nhuan\nzhi\nmi\nli\nji\ntong\nwei\nyou\n"
     "qia\nxia\nli\nyao\njiao\nzheng\nluan\njiao\ne\ne\nyu\nxie\nbu\nqiao\nqun\nfeng\nfeng\nnao\nli\nyou\n"
     "xian\nrong\ndao\nshen\ncheng\ntu\ngeng\njun\ngao\nxia\nyin\nyu\nlang\nkan\nlao\nlai\nxian\nque\nkong\n"
     "chong\nchong\nta\nlin\nhua\nju\nlai\nqi\nmin\nkun\nkun\nzu\ngu\ncui\nya\nya\ngang\nlun\nlun\nleng\njue\n"
     "duo\nzheng\nguo\nyin\ndong\nhan\nzheng\nwei\nxiao\npi\nyan\nsong\njie\nbeng\nzu\nku\ndong\nzhan\ngu\n"
     "yin\nzi\nze\nhuang\nyu\nwai\nyang\nfeng\nqiu\nyang\nti\nyi\nzhi\nshi\nzai\nyao\ne\nzhu\nkan\nlu\nyan\n"
     "mei\nhan\nji\nji\nhuan\nting\nsheng\nmei\nqian\nwu\nyu\nzong\nlan\nke\nyan\nyan\nwei\nzong\ncha\nsui\n"
     "rong\nke\nqin\nyu\nqi\nlou\ntu\ndui\nxi\nweng\ncang\ndang\nrong\njie\nkai\nliu\nwu\nsong\nqiao\nzi\n"
     "wei\nbeng\ndian\ncuo\nqian\nyong\nnie\ncuo\nji\nshi\nruo\nsong\nzong\njiang\nliao\nkang\nchan\ndie\n"
     "cen\nding\ntu\nlou\nzhang\nzhan\nzhan\nao\ncao\nqu\nqiang\ncui\nzui\ndao\ndao\nxi\nyu\npei\nlong\n"
     "xiang\nceng\nbo\nqin\njiao\nyan\nlao\nzhan\nlin\nliao\nliao\njin\ndeng\nduo\nzun\njiao\ngui\nyao\njiao\n"
     "yao\njue\nzhan\nyi\nxue\nnao\nye\nye\nyi\nnie\nxian\nji\nxie\nke\nxi\ndi\nao\nzui\nwei\nyi\nrong\ndao\n"
     "ling\njie\nyu\nyue\nyin\nru\njie\nli\ngui\nlong\nlong\ndian\nrong\nxi\nju\nchan\nying\nkui\nyan\nwei\n"
     "nao\nquan\nchao\ncuan\nluan\ndian\ndian\nnie\nyan\nyan\nyan\nkui\nyan\nchuan\nkuai\nchuan\nzhou\nhuang\n"
     "jing\nxun\nchao\nchao\nlie\ngong\nzuo\nqiao\nju\ngong\nju\nwu\npu\npu\ncha\nqiu\nqiu\nji\nyi\nsi\nba\n"
     "zhi\nzhao\nxiang\nyi\njin\nxun\njuan\nba\nxun\njin\nfu\nza\nbi\nshi\nbu\nding\nshuai\nfan\nnie\nshi\n"
     "fen\npa\nzhi\nxi\nhu\ndan\nwei\nzhang\ntang\ndai\nmo\npei\npa\ntie\nbo\nlian\nzhi\nzhou\nbo\nzhi\ndi\n"
     "mo\nyi\nyi\nping\nqia\njuan\nru\nshuai\ndai\nzheng\nshui\nqiao\nzhen\nshi\nqun\nxi\nbang\ndai\ngui\n"
     "chou\nping\nzhang\nsan\nwan\ndai\nwei\nchang\nsha\nqi\nze\nguo\nmao\ndu\nhou\nzheng\nxu\nmi\nwei\nwo\n"
     "fu\nyi\nbang\nping\ndie\ngong\npan\nhuang\ntao\nmi\njia\nteng\nhui\nzhong\nshan\nman\nmu\nbiao\nguo\n"
     "ze\nmu\nbang\nzhang\njing\nchan\nfu\nzhi\nhu\nfan\nchuang\nbi\nbi\nzhang\nmi\nqiao\nchan\nfen\nmeng\n"
     "bang\nchou\nmie\nchu\njie\nxian\nlan\ngan\nping\nnian\njian\nbing\nbing\nxing\ngan\nyao\nhuan\nyou\n"
     "you\nji\nguang\npi\nting\nze\nguang\nzhuang\nmo\nqing\nbi\nqin\ndun\nchuang\ngui\nya\nbai\njie\nxu\nlu\n"
     "wu\nzhuang\nku\nying\ndi\npao\ndian\nya\nmiao\ngeng\nci\nfu\ntong\npang\nfei\nxiang\nyi\nzhi\ntiao\n"
     "zhi\nxiu\ndu\nzuo\nxiao\ntu\ngui\nku\nmang\nting\nyou\nbu\nbing\ncheng\nlai\nbi\nji\nan\nshu\nkang\n"
     "yong\ntuo\nsong\nshu\nqing\nyu\nyu\nmiao\nsou\nce\nxiang\nfei\njiu\ne\ngui\nliu\nsha\nlian\nlang\nsou\n"
     "zhi\nbu\nqing\njiu\njiu\njin\nao\nkuo\nlou\nyin\nliao\ndai\nlu\nyi\nchu\nchan\ntu\nsi\nxin\nmiao\n"
     "chang\nwu\nfei\nguang\nku\nkuai\nbi\nqiang\nxie\nlin\nlin\nliao\nlu\nji\nying\nxian\nting\nyong\nli\n"
     "ting\nyin\nxun\nyan\nting\ndi\npai\njian\nhui\nnai\nhui\ngong\nnian\nkai\nbian\nyi\nqi\nnong\nfen\nju\n"
     "yan\nyi\nzang\nbi\nyi\nyi\ner\nsan\nshi\ner\nshi\nshi\ngong\ndiao\nyin\nhu\nfu\nhong\nwu\ntui\nchi\n"
     "jiang\nba\nshen\ndi\nzhang\njue\ntao\nfu\ndi\nmi\nxian\nhu\nchao\nnu\njing\nzhen\nyi\nmi\nquan\nwan\n"
     "shao\nruo\nxuan\njing\ndiao\nzhang\njiang\nqiang\npeng\ndan\nqiang\nbi\nbi\nshe\ndan\njian\ngou\nge\n"
     "fa\nbi\nkou\njian\nbie\nxiao\ndan\nguo\njiang\nhong\nmi\nguo\nwan\njue\nji\nji\ngui\ndang\nlu\nlu\n"
     "tuan\nhui\nzhi\nhui\nhui\nyi\nyi\nyi\nyi\nyue\nyue\nshan\nxing\nwen\ntong\nyan\nyan\nyu\nchi\ncai\n"
     "biao\ndiao\nbin\npeng\nyong\npiao\nzhang\nying\nchi\nchi\nzhuo\ntuo\nji\nfang\nzhong\nyi\nwang\nche\n"
     "bi\ndi\nling\nfu\nwang\nzheng\ncu\nwang\njing\ndai\nxi\nxun\nhen\nyang\nhuai\nlu\nhou\nwang\ncheng\n"
     "zhi\nxu\njing\ntu\ncong\nzhi\nlai\ncong\nde\npai\nxi\ndong\nji\nchang\nzhi\ncong\nzhou\nlai\nyu\nxie\n"
     "jie\njian\nshi\njia\nbian\nhuang\nfu\nxun\nwei\npang\nyao\nwei\nxi\nzheng\npiao\nti\nde\nzheng\nzhi\n"
     "bie\nde\nchong\nche\njiao\nhui\njiao\nhui\nmei\nlong\nxiang\nbao\nqu\nxin\nxin\nbi\nyi\nle\nren\ndao\n"
     "ding\ngai\nji\nren\nren\nchan\ntan\nte\nte\ngan\nqi\nshi\ncun\nzhi\nwang\nmang\nxi\nfan\nying\ntian\n"
     "min\nwen\nzhong\nchong\nwu\nji\nwu\nxi\njia\nyou\nwan\ncong\nsong\nkuai\nyu\nbian\nzhi\nqi\ncui\nchen\n"
     "tai\ntun\nqian\nnian\nhun\nxiong\nniu\nkuang\nxian\nxin\nkang\nhu\nkai\nfen\nhuai\ntai\nsong\nwu\nou\n"
     "chang\nchuang\nju\nyi\nbao\nchao\nmin\npei\nzuo\nzen\nyang\nju\nban\nnu\nnao\nzheng\npa\nbu\ntie\nhu\n"
     "hu\nju\nda\nlian\nsi\nchou\ndi\ndai\nyi\ntu\nyou\nfu\nji\npeng\nxing\nyuan\nni\nguai\nfu\nxi\nbi\nyou\n"
     "qie\nxuan\ncong\nbing\nhuang\nxu\nchu\nbi\nshu\nxi\ntan\nyong\nzong\ndui\nmo\nzhi\nyi\nshi\nnen\nxun\n"
     "shi\nxi\nlao\nheng\nkuang\nmou\nzhi\nxie\nlian\ntiao\nhuang\ndie\nhao\nkong\ngui\nheng\nxi\njiao\nshu\n"
     "si\nhu\nqiu\nyang\nhui\nhui\nchi\njia\nyi\nxiong\nguai\nlin\nhui\nzi\nxu\nchi\nshang\nnu\nhen\nen\nke\n"
     "dong\ntian\ngong\nquan\nxi\nqia\nyue\npeng\nken\nde\nhui\ne\nxiao\ntong\nyan\nkai\nce\nnao\nyun\nmang\n"
     "yong\nyong\nyuan\npi\nkun\nqiao\nyue\nyu\ntu\njie\nxi\nzhe\nlin\nti\nhan\nhao\nqie\nti\nbu\nyi\nqian\n"
     "hui\nxi\nbei\nman\nyi\nheng\nsong\nquan\ncheng\nkui\nwu\nwu\nyou\nli\nliang\nhuan\ncong\nyi\nyue\nli\n"
     "nin\nnao\ne\nque\nxuan\nqian\nwu\nmin\ncong\nfei\nbei\nde\ncui\nchang\nmen\nli\nji\nguan\nguan\nxing\n"
     "dao\nqi\nkong\ntian\nlun\nxi\nkan\ngun\nni\nqing\nchou\ndun\nguo\nzhan\njing\nwan\nyuan\njin\nji\nlan\n"
     "yu\nhuo\nhe\nquan\ntan\nti\nti\nnie\nwang\nchuo\nhu\nhun\nxi\nchang\nxin\nwei\nhui\ne\nsuo\nzong\njian\n"
     "yong\ndian\nju\ncan\ncheng\nde\nbei\nqie\ncan\ndan\nguan\nduo\nnao\nyun\nxiang\nzhui\ndie\nhuang\nchun\n"
     "qiong\nre\nxing\nce\nbian\nmin\nzong\nti\nqiao\nchou\nbei\nxuan\nwei\nge\nqian\nwei\nyu\nyu\nbi\nxuan\n"
     "huan\nmin\nbi\nyi\nmian\nyong\nkai\ndang\nyin\ne\nchen\nmao\nqia\nke\nyu\nai\nqie\nyan\nnuo\ngan\nyun\n"
     "zong\nsai\nleng\nfen\nying\nkui\nkui\nque\ngong\nyun\nsu\nsu\nqi\nyao\nsong\nhuang\nji\ngu\nju\nchuang\n"
     "ni\nxie\nkai\nzheng\nyong\ncao\nxun\nshen\nbo\nkai\nyuan\nxi\nhun\nyong\nyang\nli\nsao\ntao\nyin\nci\n"
     "xu\nqian\ntai\nhuang\nyun\nshen\nming\ngong\nshe\ncong\npiao\nmu\nmu\nguo\nchi\ncan\ncan\ncan\ncui\n"
     "min\nte\nzhang\ntong\nao\nshuang\nman\nguan\nque\nzao\njiu\nhui\nkai\nlian\nou\nsong\nqin\nyin\nlu\n"
     "shang\nwei\ntuan\nman\nqian\nshe\nyong\nqing\nkang\ndi\nzhi\nlou\njuan\nqi\nqi\nyu\nping\nliao\ncong\n"
     "you\nchong\nzhi\ntong\ncheng\nqi\nqu\npeng\nbei\nbie\nqiong\njiao\nzeng\nchi\nlian\nping\nkui\nhui\n"
     "qiao\ncheng\nyin\nyin\nxi\nxi\ndan\ntan\nduo\ndui\ndui\nsu\njue\nce\nxiao\nfan\nfen\nlao\nlao\nchong\n"
     "han\nqi\nxian\nmin\njing\nliao\nwu\ncan\njue\ncu\nxian\ntan\nsheng\npi\nyi\nchu\nxian\nnao\ndan\ntan\n"
     "jing\nsong\nhan\njiao\nwei\nxuan\ndong\nqin\nqin\nju\ncao\nken\nxie\nying\nao\nmao\nyi\nlin\nse\njun\n"
     "huai\nmen\nlan\nai\nlin\nyan\nkuo\nxia\nchi\nyu\nyin\ndai\nmeng\nai\nmeng\ndui\nqi\nmo\nlan\nmen\nchou\n"
     "zhi\nnuo\nnuo\nyan\nyang\nbo\nzhi\nkuang\nkuang\nyou\nfu\nliu\nmie\ncheng\nhui\nchan\nmeng\nlan\nhuai\n"
     "xuan\nrang\nchan\nji\nju\nhuan\nshe\nyi\nlian\nnan\nmi\ntang\njue\ngang\ngang\nzhuang\nge\nyue\nwu\n"
     "jian\nxu\nshu\nrong\nxi\ncheng\nwo\njie\nge\njian\nqiang\nhuo\nqiang\nzhan\ndong\nqi\njia\ndie\nzei\n"
     "jia\nji\nzhi\nkan\nji\nkui\ngai\ndeng\nzhan\nqiang\nge\njian\njie\nyu\njian\nyan\nlu\nhu\nzhan\nxi\nxi\n"
     "chuo\ndai\nqu\nhu\nhu\nhu\ne\nshi\nti\nmao\nhu\nli\nfang\nsuo\nbian\ndian\njiong\nshang\nyi\nyi\nshan\n"
     "hu\nfei\nyan\nshou\nshou\ncai\nzha\nqiu\nle\npu\nba\nda\nreng\nfan\nru\nzai\ntuo\nzhang\ndiao\nkang\n"
     "yu\nku\ngan\nshen\ncha\ntuo\ngu\nkou\nwu\nden\nqian\nzhi\nren\nkuo\nmen\nsao\nyang\nniu\nban\nche\nrao\n"
     "xi\nqian\nban\njia\nyu\nfu\nao\nxi\npi\nzhi\nzhi\ne\nden\nzhao\ncheng\nji\nyan\nkuang\nbian\nchao\nju\n"
     "wen\nhu\nyue\njue\nba\nqin\ndan\nzheng\nyun\nwan\nne\nyi\nshu\nzhua\npou\ntou\ndou\nkang\nzhe\npou\nfu\n"
     "pao\nba\nao\nze\ntuan\nkou\nlun\nqiang\nyun\nhu\nbao\nbing\nzhi\npeng\nnan\nbu\npi\ntai\nyao\nzhen\n"
     "zha\nyang\nbao\nhe\nni\nye\ndi\nchi\npi\njia\nmo\nmei\nchen\nya\nchou\nqu\nmin\nchu\njia\nfu\nzha\nzhu\n"
     "dan\nchai\nmu\nnian\nla\nfu\npao\nban\npai\nlin\nna\nguai\nqian\nju\nta\nba\ntuo\ntuo\nao\nju\nzhuo\n"
     "pan\nzhao\nbai\nbai\ndi\nni\nju\nkuo\nlong\njian\nqia\nyong\nlan\nning\nbo\nze\nqian\nhen\nkuo\nshi\n"
     "jie\nzheng\nnin\ngong\ngong\nquan\nshuan\ncun\nza\nkao\nyi\nxie\nce\nhui\npin\nzhuai\nshi\nna\nbai\n"
     "chi\ngua\nzhi\nkuo\nduo\nduo\nzhi\nqie\nan\nnong\nzhen\nge\njiao\nkua\ndong\nna\ntiao\nlie\nzha\nlu\n"
     "die\nwa\njue\nlie\nju\nzhi\nluan\nya\nwo\nta\nxie\nnao\ndang\njiao\nzheng\nji\nhui\nxian\nyu\nai\ntuo\n"
     "nuo\ncuo\nbo\ngeng\nti\nzhen\ncheng\nsa\nsa\nkeng\nmei\nnong\nju\npeng\njian\nyi\nting\nshan\nrua\nwan\n"
     "xie\ncha\nfeng\njiao\nwu\njun\njiu\ntong\nkun\nhuo\ntu\nzhuo\npou\nlu\nba\nhan\nshao\nnie\njuan\nze\n"
     "shu\nye\njue\nbu\nwan\nbu\nzun\nye\nzhai\nlu\nsou\ntuo\nlao\nsun\nbang\njian\nhuan\ndao\nwei\nwan\nqin\n"
     "peng\nshe\nlie\nmin\nmen\nfu\nbai\nju\ndao\nwo\nai\njuan\nyue\nzong\nchen\nchui\njie\ntu\nben\nna\n"
     "nian\nruo\nzuo\nwo\nqi\nxian\ncheng\ndian\nsao\nlun\nqing\ngang\nduo\nshou\ndiao\npou\ndi\nzhang\nhun\n"
     "ji\ntao\nqia\nqi\npai\nshu\nqian\nling\nye\nya\njue\nzheng\nliang\ngua\nyi\nhuo\nshan\nzheng\nlue\ncai\n"
     "tan\nche\nbing\njie\nti\nkong\ntui\nyan\ncuo\nzhou\nju\ntian\nqian\nken\nbai\npa\njie\nlu\nguai\nming\n"
     "jie\nzhi\ndan\nmeng\ncan\nsao\nguan\npeng\nyuan\nnuo\njian\nzheng\njiu\njian\nyu\nyan\nkui\nnan\nhong\n"
     "rou\npi\nwei\nsai\nzou\nxuan\nmiao\nti\nnie\ncha\nshi\nzong\nzhen\nyi\nxun\nyong\nbian\nyang\nhuan\n"
     "yan\nzan\nan\nxu\nya\nwo\nke\nchuai\nji\nti\nla\nla\nchen\nkai\njiu\njiu\ntu\njie\nhui\ngen\nchong\n"
     "xiao\ndie\nxie\nyuan\nqian\nye\ncha\nzha\nbei\nyao\nwei\nbeng\nlan\nwen\nqin\nchan\nge\nlou\nzong\ngen\n"
     "jiao\ngou\nqin\nrong\nque\nchou\nchuai\nzhan\nsun\nsun\nbo\nchu\nrong\nbang\ncuo\nsao\nke\nyao\ndao\n"
     "zhi\nnu\nla\njian\nsou\nqiu\ngao\nxian\nshuo\nsang\njin\nmie\ne\nchui\nnuo\nshan\nta\nzha\ntang\npan\n"
     "ban\nda\nli\ntao\nhu\nzhi\nwa\nhua\nqian\nwen\nqiang\ntian\nzhen\ne\nxie\nnuo\nquan\ncha\nzha\nge\nwu\n"
     "en\nshe\nkang\nshe\nshu\nbai\nyao\nbin\nsou\ntan\nsa\nchan\nsuo\njiu\nchong\nchuang\nguai\nbing\nfeng\n"
     "shuai\ndi\nqi\nsou\nzhai\nlian\ncheng\nchi\nguan\nlu\nluo\nlou\nzong\ngai\nhu\nzha\nchuang\ntang\nhua\n"
     "cui\nnai\nmo\njiang\ngui\nying\nzhi\nao\nzhi\nnie\nman\nchan\nkou\nchu\nshe\ntuan\njiao\nmo\nmo\nzhe\n"
     "can\nkeng\nbiao\njiang\nyao\ngou\nqian\nliao\nji\nying\njue\npie\npie\nlao\ndun\nxian\nruan\ngui\nzan\n"
     "yi\nxian\ncheng\ncheng\nsa\nnao\nhong\nsi\nhan\nguang\nda\nzun\nnian\nlin\nzheng\nhui\nzhuang\njiao\n"
     "ji\ncao\ndan\ndan\nche\nbo\nche\njue\nfu\nliao\nben\nfu\nqiao\nbo\ncuo\nzhuo\nzhuan\nwei\npu\nqin\ndun\n"
     "nian\nhua\nxie\nlu\njiao\ncuan\nta\nhan\nqiao\nwo\njian\ngan\nyong\nlei\nnang\nlu\nshan\nzhuo\nze\npu\n"
     "chuo\nji\ndang\nse\ncao\nqing\nqing\nhuan\njie\nqin\nkuai\ndan\nxie\nka\npi\nbai\nao\nju\nye\ne\nmeng\n"
     "sou\nmi\nji\ntai\nzhuo\ndao\nxing\nlan\nca\nju\nye\nru\nye\nye\nni\nwo\njie\nbin\nning\nge\nzhi\nzhi\n"
     "kuo\nmo\njian\nxie\nlie\ntan\nbai\nsou\nlu\nlue\nrao\nti\npan\nyang\nlei\nca\nshu\nzan\nnian\nxian\n"
     "jun\nhuo\nli\nla\nhuan\nying\nlu\nlong\nqian\nqian\nzan\nqian\nlan\nxian\nying\nmei\nrang\nchan\nweng\n"
     "cuan\nxie\nshe\nluo\njun\nmi\nchi\nzan\nluan\ntan\nzuan\nli\ndian\nwa\ndang\njiao\njue\nlan\nli\nnang\n"
     "zhi\ngui\ngui\nqi\nxun\npu\npu\nshou\nkao\nyou\ngai\nyi\ngong\ngan\nban\nfang\nzheng\npo\ndian\nkou\n"
     "min\nwu\ngu\nhe\nce\nxiao\nmi\nchu\nge\ndi\nxu\njiao\nmin\nchen\njiu\nshen\nduo\nyu\nchi\nao\nbai\nxu\n"
     "jiao\nduo\nlian\nnie\nbi\nchang\ndian\nduo\nyi\ngan\nsan\nke\nyan\ndun\nji\ntou\nxiao\nduo\njiao\njing\n"
     "yang\nxia\nmin\nshu\nai\nqiao\nai\nzheng\ndi\nzhen\nfu\nshu\nliao\nqu\nxiong\nyi\njiao\nshan\njiao\n"
     "zhuo\nyi\nlian\nbi\nli\nxiao\nxiao\nwen\nxue\nqi\nqi\nzhai\nbin\njue\nzhai\nlang\nfei\nban\nban\nlan\n"
     "yu\nlan\nwei\ndou\nsheng\nliao\njia\nhu\nxie\njia\nyu\nzhen\njiao\nwo\ntiao\ndou\njin\nchi\nyin\nfu\n"
     "qiang\nzhan\nqu\nzhuo\nzhan\nduan\ncuo\nsi\nxin\nzhuo\nzhuo\nqin\nlin\nzhuo\nchu\nduan\nzhu\nfang\n"
     "chan\nhang\nyu\nshi\npei\nyou\nmei\npang\nqi\nzhan\nmao\nlu\npei\npi\nliu\nfu\nfang\nxuan\njing\njing\n"
     "ni\nzu\nzhao\nyi\nliu\nshao\njian\nyu\nyi\nqi\nzhi\nfan\npiao\nfan\nzhan\nkuai\nsui\nyu\nwu\nji\nji\n"
     "ji\nhuo\nri\ndan\njiu\nzhi\nzao\nxie\ntiao\nxun\nxu\nga\nla\ngan\nhan\ntai\ndi\nxu\nchan\nshi\nkuang\n"
     "yang\nshi\nwang\nmin\nmin\ntun\nchun\nwu\nyun\nbei\nang\nze\nban\njie\nkun\nsheng\nhu\nfang\nhao\ngui\n"
     "chang\nxuan\nming\nhun\nfen\nqin\nhu\nyi\nxi\nxin\nyan\nze\nfang\ntan\nshen\nju\nyang\nzan\nbing\nxing\n"
     "ying\nxuan\npo\nzhen\nling\nchun\nhao\nmei\nzuo\nmo\nbian\nxu\nhun\nzhao\nzong\nshi\nshi\nyu\nfei\ndie\n"
     "mao\nni\nchang\nwen\ndong\nai\nbing\nang\nzhou\nlong\nxian\nkuang\ntiao\nchao\nshi\nhuang\nhuang\nxuan\n"
     "kui\nxu\njiao\njin\nzhi\njin\nshang\ntong\nhong\nyan\ngai\nxiang\nshai\nxiao\nye\nyun\nhui\nhan\nhan\n"
     "jun\nwan\nxian\nkun\nzhou\nxi\ncheng\nsheng\nbu\nzhe\nzhe\nwu\nwan\nhui\nhao\nchen\nwan\ntian\nzhuo\n"
     "zui\nzhou\npu\njing\nxi\nshan\nni\nxi\nqing\nqi\njing\ngui\nzheng\nyi\nzhi\nan\nwan\nlin\nliang\nchang\n"
     "wang\nxiao\nzan\nfei\nxuan\ngeng\nyi\nxia\nyun\nhui\nxu\nmin\nkui\nye\nying\nshu\nwei\nshu\nqing\nmao\n"
     "nan\njian\nnuan\nan\nyang\nchun\nyao\nsuo\npu\nming\njiao\nkai\ngao\nweng\nchang\nqi\nhao\nyan\nli\nai\n"
     "ji\nji\nmen\nzan\nxie\nhao\nmu\nmo\ncong\nni\nzhang\nhui\nbao\nhan\nxuan\nchuan\nliao\nxian\ntan\njing\n"
     "pie\nlin\ntun\nxi\nyi\nji\nhuang\ndai\nye\nye\nli\ntan\ntong\nxiao\nfei\nshen\nzhao\nhao\nyi\nxiang\n"
     "xing\nshen\njiao\nbao\njing\nyan\nai\nye\nru\nshu\nmeng\nxun\nyao\npu\nli\nchen\nkuang\ndie\nliao\nyan\n"
     "huo\nlu\nxi\nrong\nlong\nnang\nluo\nluan\nshai\ntang\nyan\nzhu\nyue\nyue\nqu\nye\ngeng\nye\nhu\nhe\n"
     "shu\ncao\ncao\nsheng\nman\nceng\nceng\nti\nzui\ncan\nxu\nhui\nyin\nqie\nfen\npi\nyue\nyou\nruan\npeng\n"
     "fen\nfu\nling\nfei\nqu\nti\nnu\ntiao\nshuo\nzhen\nlang\nlang\nzui\nming\nhuang\nwang\ntun\nchao\nji\n"
     "qi\nying\nzong\nwang\ntong\nlang\nlao\nmeng\nlong\nmu\ndeng\nwei\nmo\nben\nzha\nshu\nshu\nmu\nzhu\nren\n"
     "ba\npu\nduo\nduo\ndao\nli\ngui\nji\njiu\nbi\nxiu\ncheng\nci\nsha\nru\nza\nquan\nqian\nyu\ngan\nwu\ncha\n"
     "shan\nxun\nfan\nwu\nzi\nli\nxing\ncai\ncun\nren\nbiao\ntuo\ndi\nzhang\nmang\nchi\nyi\ngai\ngong\ndu\n"
     "li\nqi\nshu\ngang\ntiao\njiang\nmian\nwan\nlai\njiu\nmang\nyang\nma\nmiao\nsi\nyuan\nhang\nfei\nbei\n"
     "jie\ndong\ngao\nyao\nxian\nchu\nchun\npa\nshu\nhua\nxin\nchou\nzhu\nchou\nsong\nban\nsong\nji\nwo\njin\n"
     "gou\nji\nmao\npi\nbi\nwang\nang\nfang\nfen\nyi\nfu\nnan\nxi\nhu\nya\ndou\nxin\nzhen\nyao\nlin\nrui\ne\n"
     "mei\nzhao\nguo\nzhi\ncong\nyun\nzui\nsheng\nshu\nzao\ndi\nli\nlu\njian\ncheng\nsong\nqiang\nfeng\nzhan\n"
     "xiao\nxian\nku\nping\ntai\nxi\nzhi\nguai\nxiao\njia\njia\ngou\nbao\nmo\nyi\nye\nye\nshi\nnie\nbi\nduo\n"
     "yi\nling\nbing\nni\nla\nhe\nban\nfan\nzhong\ndai\nci\nyang\nfu\nbai\nmou\ngan\nqi\nran\nrou\nmao\nshao\n"
     "song\nzhe\nxia\nyou\nshen\ngui\ntuo\nzha\nnan\nning\nyong\ndi\nzhi\nzha\ncha\ndan\ngu\nbu\njiu\nao\nfu\n"
     "jian\nba\nduo\nke\nnai\nzhu\nbi\nliu\nchai\nshan\nsi\nchu\npei\nshi\nguai\nzha\nyao\ncheng\njiu\nshi\n"
     "zhi\nliu\nmei\nli\nrong\nzha\nzao\nbiao\nzhan\nzhi\nlong\ndong\nlu\nsheng\nli\nlan\nyong\nshu\nxun\n"
     "shuan\nqi\nzhen\nqi\nli\nyi\nxiang\nzhen\nli\nse\ngua\nkan\nben\nren\nxiao\nbai\nren\nbing\nzi\nchou\n"
     "yi\nci\nxu\nzhu\njian\nzui\ner\ner\nyou\nfa\ngong\nkao\nlao\nzhan\nlie\nyin\nyang\nhe\ngen\nyi\nshi\n"
     "ge\nzai\nluan\nfu\njie\nheng\ngui\ntao\nguang\nwei\nkuang\nru\nan\nan\njuan\nyi\nzhuo\nku\nzhi\nqiong\n"
     "tong\nsang\nsang\nhuan\nju\njiu\nxue\nduo\nzhui\nyu\nzan\n"},
    {0x685C, "ying\njie\nliu\nzhan\nya\nrao\nzhen\ndang\nqi\nqiao\nhua\ngui\njiang\nzhuang\nxun\nsuo\nsha\nzhen\nbei\n"
     "ting\nkuo\njing\npo\nben\nfu\nrui\ntong\njue\nxi\nlang\nliu\nfeng\nqi\nwen\njun\ngan\nsu\nliang\nqiu\n"
     "ting\nyou\nmei\nbang\nlong\npeng\nzhuang\ndi\nxuan\ntu\nzao\nao\ngu\nbi\ndi\nhan\nzi\nzhi\nren\nbei\n"
     "geng\njian\nhuan\nwan\nnuo\njia\ntiao\nji\nxiao\nlu\nhun\nshao\ncen\nfen\nsong\nmeng\nwu\nli\nli\ndou\n"
     "qin\nying\nsuo\nju\nti\nxie\nkun\nzhuo\nshu\nchan\nfan\nwei\njing\nli\nbin\nxia\nfo\ntao\nzhi\nlai\n"
     "lian\njian\nzhuo\nling\nli\nqi\nbing\nlun\ncong\nqian\nmian\nqi\nqi\ncai\ngun\nchan\nde\nfei\npai\n"
     "bang\nbang\nhun\nzong\ncheng\nzao\nji\nli\npeng\nyu\nyu\ngu\njun\ndong\ntang\ngang\nwang\ndi\ncuo\nfan\n"
     "cheng\nzhan\nqi\nyuan\nyan\nyu\nquan\nyi\nsen\nren\nchui\nleng\nqi\nzhuo\nfu\nke\nlai\nzou\nzou\nzhao\n"
     "guan\nfen\nfen\nshen\nqing\nni\nwan\nguo\nlu\nhao\njie\nyi\nchou\nju\nju\ncheng\nzuo\nliang\nqiang\n"
     "zhi\nchui\nya\nju\nbei\njiao\nzhuo\nzi\nbin\npeng\nding\nchu\nchang\nmen\nhua\njian\ngui\nxi\ndu\nqian\n"
     "dao\ngui\ndian\nluo\nzhi\nquan\nming\nfu\ngeng\npeng\nshan\nyi\ntuo\nsen\nduo\nye\nfu\nwei\nwei\nduan\n"
     "jia\nzong\njian\nyi\nshen\nxi\nyan\nyan\nchuan\njian\nchun\nyu\nhe\nzha\nwo\npian\nbi\nyao\nhuo\nxu\n"
     "ruo\nyang\nla\nyan\nben\nhui\nkui\njie\nkui\nsi\nfeng\nxie\ntuo\nzhi\njian\nmu\nmao\nchu\nhu\nhu\nlian\n"
     "leng\nting\nnan\nyu\nyou\nmei\nsong\nxuan\nxuan\nyang\nzhen\npian\nye\nji\njie\nye\nchu\ndun\nyu\nzou\n"
     "wei\nmei\nti\nji\njie\nkai\nqiu\nying\nrou\nhuang\nlou\nle\nquan\nxiang\npin\nshi\ngai\ntan\nlan\nwen\n"
     "yu\nchen\nlu\nju\nshen\nchu\nbi\nxie\njia\nyi\nzhan\nfu\nnuo\nmi\nlang\nrong\ngu\njian\nju\nta\nyao\n"
     "zhen\nbang\nsha\nyuan\nzi\nming\nsu\njia\nyao\njie\nhuang\ngan\nfei\nzha\nqian\nma\nsun\nyuan\nxie\n"
     "rong\nshi\nzhi\ncui\nwen\nting\nliu\nrong\ntang\nque\nzhai\nsi\nsheng\nta\nke\nxi\ngu\nqi\ngao\ngao\n"
     "sun\npan\ntao\nge\nchun\ndian\nnou\nji\nshuo\ngou\nchui\nqiang\ncha\nqian\nhuai\nmei\nxu\ngang\ngao\n"
     "zhuo\ntuo\nqiao\nyang\ndian\njia\nkan\nzui\ndao\nlong\nbin\nzhu\nsang\nxi\nji\nlian\nhui\nyong\nqian\n"
     "guo\ngai\ngai\ntuan\nhua\nqi\nsen\ncui\npeng\nyou\nhu\njiang\nhu\nhuan\ngui\nnie\nyi\ngao\nkang\ngui\n"
     "gui\ncao\nman\njin\ndi\nzhuang\nle\nlang\nchen\ncong\nli\nxiu\nqing\nshuang\nfan\ntong\nguan\nze\nsu\n"
     "lei\nlu\nliang\nmi\nlou\nchao\nsu\nke\nchu\ntang\nbiao\nlu\njiu\nzhe\nzha\nshu\nzhang\nman\nmo\nniao\n"
     "yang\ntiao\npeng\nzhu\nsha\nxi\nquan\nheng\njian\ncong\nji\nyan\nqiang\nxue\nying\ner\nxun\nzhi\nqiao\n"
     "zui\ncong\npu\nshu\nhua\nkui\nzhen\nzun\nyue\nshan\nxi\nchun\ndian\nfa\ngan\nmo\nwu\nqiao\nrao\nlin\n"
     "liu\nqiao\nxian\nrun\nfan\nzhan\ntuo\nlao\nyun\nshun\ndun\ncheng\ntang\nmeng\nju\ncheng\nsu\njue\njue\n"
     "dian\nhui\nji\nnuo\nxiang\ntuo\nning\nrui\nzhu\ntong\nzeng\nfen\nqiong\nran\nheng\nqian\ngu\nliu\nlao\n"
     "gao\nchu\nxi\nsheng\nzi\nsan\nji\ndou\njing\nlu\njian\nchu\nyuan\nta\nshu\njiang\ntan\nlin\nnong\nyin\n"
     "xi\nhui\nshan\nzui\nxuan\ncheng\ngan\nju\nzui\nyi\nqin\npu\nyan\nlei\nfeng\nhui\ndang\nji\nsui\nbo\n"
     "ping\ncheng\nchu\nzhua\ngui\nji\njie\njia\nqing\nzhai\njian\nqiang\ndao\nyi\nbiao\nsong\nshe\nlin\nli\n"
     "cha\nmeng\nyin\ntao\ntai\nmian\nqi\ntuan\nbin\nhuo\nji\nqian\nni\nning\nyi\ngao\nkan\nyin\nnou\nqing\n"
     "yan\nqi\nmi\nzhao\ngui\nchun\nji\nkui\npo\ndeng\nchu\nge\nmian\nyou\nzhi\nhuang\nqian\nlei\nlei\nsa\n"
     "lu\nli\ncuan\nlu\nmie\nhui\nou\nlu\nzhi\ngao\ndu\nyuan\nli\nfei\nzhuo\nsou\nlian\njiang\nchu\nqing\n"
     "zhu\nlu\nyan\nli\nzhu\nchen\njie\ne\nsu\nhuai\nnie\nyu\nlong\nlai\njiao\nxian\ngui\nju\nxiao\nling\n"
     "ying\njian\nyin\nyou\nying\nxiang\nnong\nbo\nchan\nlan\nju\nshuang\nshe\nwei\ncong\nquan\nqu\ncang\n"
     "jiu\nyu\nluo\nli\ncuan\nluan\ndang\njue\nyan\nlan\nlan\nzhu\nlei\nli\nba\nnang\nyu\nling\nguang\nqian\n"
     "ci\nhuan\nxin\nyu\nyi\nqian\nou\nxu\nchao\nchu\nqi\nkai\nyi\njue\nxi\nxu\nhe\nyu\nkui\nlang\nkuan\n"
     "shuo\nxi\nai\nyi\nqi\nchua\nchi\nqin\nkuan\nkan\nkuan\nkan\nchuan\nsha\ngua\nyin\nxin\nxie\nyu\nqian\n"
     "xiao\nye\nge\nwu\ntan\njin\nou\nhu\nti\nhuan\nxu\npen\nxi\nxiao\nchua\nshe\nshan\nhan\nchu\nyi\ne\nyu\n"
     "chuo\nhuan\nzhi\nzheng\nci\nbu\nwu\nqi\nbu\nbu\nwai\nju\nqian\nchi\nse\nchi\nse\nzhong\nsui\nsui\nli\n"
     "ze\nyu\nli\ngui\ndai\ne\nsi\njian\nzhe\nmo\nmo\nyao\nmo\ncu\nyang\ntian\nsheng\ndai\nshang\nxu\nxun\n"
     "shu\ncan\njue\npiao\nqia\nqiu\nsu\nqing\nyun\nlian\nyi\nfou\nzhi\nye\ncan\nhun\ndan\nji\ndie\nzhen\n"
     "yun\nwen\nchou\nbin\nti\njin\nshang\nyin\ndiao\njiu\nhui\ncuan\nyi\ndan\ndu\njiang\nlian\nbin\ndu\n"
     "jian\njian\nshu\nou\nduan\nzhu\nyin\nqing\nyi\nsha\nqiao\nke\nxiao\nxun\ndian\nhui\nhui\ngu\nqiao\nji\n"
     "yi\nou\nhui\nduan\nyi\nxiao\nwu\nguan\nmu\nmei\nmei\nai\njie\ndu\nyu\nbi\nbi\nbi\npi\npi\nbi\nchan\n"
     "mao\nhao\ncai\npi\nlie\njia\nzhan\nsai\nmu\ntuo\nxun\ner\nrong\nxian\nju\nmu\nhao\nqiu\ndou\nsha\ntan\n"
     "pei\nju\nduo\ncui\nbi\nsan\nsan\nmao\nsai\nshu\nshu\ntuo\nhe\njian\nta\nsan\nlu\nmu\nmao\ntong\nrong\n"
     "chang\npu\nlu\nzhan\nsao\nzhan\nmeng\nlu\nqu\ndie\nshi\ndi\nmin\njue\nmang\nqi\npie\nnai\nqi\ndao\n"
     "xian\nchuan\nfen\nyang\nnei\nbin\nfu\nshen\ndong\nqing\nqi\nyin\nxi\nhai\nyang\nan\nya\nke\nqing\nya\n"
     "dong\ndan\nlu\nqing\nyang\nyun\nyun\nshui\nshui\nzheng\nbing\nyong\ndang\nshui\nle\nni\ntun\nfan\ngui\n"
     "ting\nzhi\nqiu\nbin\nze\nmian\ncuan\nhui\ndiao\nhan\ncha\nzhuo\nchuan\nwan\nfan\nda\nxi\ntuo\nmang\n"
     "qiu\nqi\nshan\npin\nhan\nqian\nwu\nwu\nxun\nsi\nru\ngong\njiang\nchi\nwu\ntu\njiu\ntang\nzhi\nzhi\n"
     "qian\nmi\ngu\nwang\njing\njing\nrui\njun\nhong\ntai\nquan\nji\nbian\nbian\ngan\nwen\nzhong\nfang\n"
     "xiong\njue\nhu\nniu\nqi\nfen\nxu\nxu\nqin\nyi\nwo\nyun\nyuan\nhang\nyan\nshen\nchen\ndan\nyou\ndun\nhu\n"
     "huo\nqi\nmu\nnu\nmei\nda\nmian\nmi\nchong\npang\nbi\nsha\nzhi\npei\npan\nzhui\nza\ngou\nliu\nmei\nze\n"
     "feng\nou\nli\nlun\ncang\nfeng\nwei\nhu\nmo\nmei\nshu\nju\nza\ntuo\ntuo\ntuo\nhe\nli\nmi\nyi\nfa\nfei\n"
     "you\ntian\nzhi\nzhao\ngu\nzhan\nyan\nsi\nkuang\njiong\nju\nxie\nqiu\nyi\njia\nzhong\nquan\npo\nhui\nmi\n"
     "ben\nze\nzhu\nle\nyou\ngu\nhong\ngan\nfa\nmao\nsi\nhu\nping\nci\nfan\nzhi\nsu\nning\ncheng\nling\npao\n"
     "bo\nqi\nsi\nni\nju\nsa\nzhu\nsheng\nlei\nxuan\njue\nfu\npan\nmin\ntai\nyang\nji\nyong\nguan\nbeng\nxue\n"
     "long\nlu\ndan\nluo\nxie\npo\nze\njing\nyin\npan\njie\nye\nhui\nhui\nzai\ncheng\nyin\nwei\nhou\njian\n"
     "yang\nlie\nsi\nji\ner\nxing\nfu\nsa\nse\nzhi\nyin\nwu\nxi\nkao\nzhu\njiang\nluo\nluo\nan\ndong\nti\n"
     "mou\nlei\nyi\nmi\nquan\njin\npo\nwei\nxiao\nxie\nhong\nxu\nsu\nkuang\ntao\nqie\nju\ner\nzhou\nru\nping\n"
     "xun\nxiong\nzhi\nguang\nhuan\nming\nhuo\nwa\nqia\npai\nwu\nqu\nliu\nyi\njia\njing\nqian\njiang\njiao\n"
     "zhen\nshi\nzhuo\nce\nfa\nhui\nji\nliu\nchan\nhun\nhu\nnong\nxun\njin\nlie\nqiu\nwei\nzhe\njun\nhan\n"
     "bang\nmang\nzhuo\nyou\nxi\nbo\ndou\nhuan\nhong\nyi\npu\nying\nlan\nhao\nlang\nhan\nli\ngeng\nfu\nwu\n"
     "lian\nchun\nfeng\nyi\nyu\ntong\nlao\nhai\njin\njia\nchong\njiong\nmei\nsui\ncheng\npei\nxian\nshen\ntu\n"
     "kun\nping\nnie\nhan\njing\nxiao\nshe\nnian\ntu\nyong\nxiao\nxian\nting\ne\nsu\ntun\njuan\ncen\nti\nli\n"
     "shui\nsi\nlei\nshui\ntao\ndu\nlao\nlai\nlian\nwei\nwo\nyun\nhuan\ndi\nheng\nrun\njian\nzhang\nse\nfu\n"
     "guan\nxing\nshou\nshuan\nya\nchuo\nzhang\nye\nkong\nwo\nhan\ntuo\ndong\nhe\nwo\nju\nshe\nliang\nhun\n"
     "ta\nzhuo\ndian\nqie\nde\njuan\nzi\nxi\nxiao\nqi\ngu\nguo\nyan\nlin\ntang\nzhou\npeng\nhao\nchang\nshu\n"
     "qi\nfang\nzhi\nlu\nnao\nju\ntao\ncong\nlei\nzhe\nping\nfei\nsong\ntian\npi\ndan\nyu\nni\nyu\nlu\ngan\n"
     "mi\njing\nling\nlun\nyin\ncui\nqu\nhuai\nyu\nnian\nshen\nbiao\nchun\nhu\nyuan\nlai\nhun\nqing\nyan\n"
     "qian\ntian\nmiao\nzhi\nyin\nbo\nben\nyuan\nwen\nruo\nfei\nqing\nyuan\nke\nji\nshe\nyuan\nse\nlu\nzi\n"
     "du\nyi\njian\nmian\npai\nxi\nyu\nyuan\nshen\nshen\nrou\nhuan\nzhu\njian\nnuan\nyu\nqiu\nting\nqu\ndu\n"
     "fan\nzha\nbo\nwo\nwo\ndi\nwei\nwen\nru\nxie\nce\nwei\nhe\ngang\nyan\nhong\nxuan\nmi\nke\nmao\nying\n"
     "yan\nyou\nhong\nmiao\nsheng\nmei\nzai\nhun\nnai\ngui\nchi\ne\npai\nmei\nlian\nqi\nqi\nmei\ntian\ncou\n"
     "wei\ncan\ntuan\nmian\nhui\nmo\nxu\nji\npen\njian\njian\nhu\nfeng\nxiang\nyi\nyin\nzhan\nshi\njie\n"
     "cheng\nhuang\ntan\nyu\nbi\nmin\nshi\ntu\nsheng\nyong\nju\ndong\ntuan\njiao\njiao\nqiu\nyan\ntang\nlong\n"
     "huo\nyuan\nnan\nban\nyou\nquan\nzhuang\nliang\nchan\nxian\nchun\nnie\nzi\nwan\nshi\nman\nying\nla\nkui\n"
     "feng\njian\nxu\nlou\nwei\ngai\nbo\nying\npo\njin\nyan\ntang\nyuan\nsuo\nyuan\nlian\nyao\nmeng\nzhun\n"
     "cheng\nke\ntai\nta\nwa\nliu\ngou\nsao\nming\nzha\nshi\nyi\nlun\nma\npu\nwei\nli\nzai\nwu\nxi\nwen\n"
     "qiang\nze\nshi\nsu\nai\nqin\nsou\nyun\nxiu\nyin\nrong\nhun\nsu\nsuo\nni\nta\nshi\nru\nai\npan\nchu\n"
     "chu\npang\nweng\ncang\nmie\nge\ndian\nhao\nhuang\nxi\nzi\ndi\nzhi\nxing\nfu\njie\nhua\nge\nzi\ntao\n"
     "teng\nsui\nbi\njiao\nhui\ngun\nyin\ngao\nlong\nzhi\nyan\nshe\nman\nying\nchun\nlu\nlan\nluan\nyao\nbin\n"
     "tan\nyu\nxiu\nhu\nbi\nbiao\nzhi\njiang\nkou\nshen\nshang\ndi\nmi\nao\nlu\nhu\nhu\nyou\nchan\nfan\nyong\n"
     "gun\nman\nqing\nyu\npiao\nji\nya\nchao\nqi\nxi\nji\nlu\nlou\nlong\njin\nguo\ncong\nlou\nzhi\ngai\n"
     "qiang\nli\nyan\ncao\njiao\ncong\nchun\ntuan\nou\nteng\nye\nxi\nmi\ntang\nmo\nshang\nhan\nlian\nlan\nwa\n"
     "chi\ngan\nfeng\nxuan\nyi\nman\nzi\nmang\nkang\nluo\npeng\nshu\nzhang\nzhang\nzhuang\nxu\nhuan\nhuo\n"
     "jian\nyan\nshuang\nliao\ncui\nti\nyang\njiang\ncong\nying\nhong\nxiu\nshu\nguan\nying\nxiao\nzong\nkun\n"
     "xu\nlian\nzhi\nwei\npi\nyu\njiao\npo\ndang\nhui\njie\nwu\npa\nji\npan\nwei\nsu\nqian\nqian\nxi\nlu\nxi\n"
     "xun\ndun\nhuang\nmin\nrun\nsu\nlao\nzhen\ncong\nyi\nzhe\nwan\nshan\ntan\nchao\nxun\nkui\nye\nshao\ntu\n"
     "zhu\nsa\nhei\nbi\nshan\nchan\nchan\nshu\ntong\npu\nlin\nwei\nse\nse\ncheng\njiong\ncheng\nhua\njiao\n"
     "lao\nche\ngan\ncun\nhong\nsi\nshu\npeng\nhan\nyun\nliu\nhong\nfu\nhao\nhe\nxian\njian\nshan\nxi\nyu\n"
     "lu\nlan\nning\nyu\nlin\nmian\nzao\ndang\nhuan\nze\nxie\nyu\nli\nshi\nxue\nling\nwan\nzi\nyong\nhui\n"
     "can\nlian\ndian\nye\nao\nhuan\nzhen\nchan\nman\ndan\ndan\nyi\nsui\npi\nju\nta\nqin\nji\nzhuo\nlian\n"
     "nong\nguo\njin\nfen\nse\nji\nsui\nhui\nchu\nta\nsong\nding\nse\nzhu\nlai\nbin\nlian\nmi\nshi\nshu\nmi\n"
     "ning\nying\nying\nmeng\njin\nqi\nbi\nji\nhao\nru\ncui\nwo\ntao\nyin\nyin\ndui\nci\nhuo\nqing\nlan\njun\n"
     "ai\npu\nzhuo\nwei\nbin\ngu\nqian\nying\nbin\nkuo\nfei\ncang\nme\njian\nwei\nluo\nzan\nlu\nli\nyou\n"
     "yang\nlu\nsi\nzhi\nying\ndu\nwang\nhui\nxie\npan\nshen\nbiao\nchan\nmo\nliu\njian\npu\nse\ncheng\ngu\n"
     "bin\nhuo\nxian\nlu\nqin\nhan\nying\nrong\nli\njing\nxiao\nying\nsui\nwei\nxie\nhuai\nxue\nzhu\nlong\n"
     "lai\ndui\nfan\nhu\nlai\nshu\nling\nying\nmi\nji\nlian\njian\nying\nfen\nlin\nyi\njian\nyue\nchan\ndai\n"
     "rang\njian\nlan\nfan\nshuang\nyuan\nzhuo\nfeng\nshe\nlei\nlan\ncong\nqu\nyong\nqian\nfa\nguan\njue\n"
     "yan\nhao\nying\nsa\nzan\nluan\nyan\nli\nmi\nshan\ntan\ndang\njiao\nchan\nying\nhao\nba\nzhu\nlan\nlan\n"
     "nang\nwan\nluan\nxun\nxian\nyan\ngan\nyan\nyu\nhuo\nbiao\nmie\nguang\ndeng\nhui\nxiao\nxiao\nhui\nhong\n"
     "ling\nzao\nzhuan\njiu\nzha\nxie\nchi\nzhuo\nzai\nzai\ncan\nyang\nqi\nzhong\nfen\nniu\njiong\nwen\npu\n"
     "yi\nlu\nchui\npi\nkai\npan\nyan\nkai\npang\nmu\nchao\nliao\ngui\nkang\ndun\nguang\nxin\nzhi\nguang\n"
     "guang\nwei\nqiang\nbian\nda\nxia\nzheng\nzhu\nke\nzhao\nfu\nba\nxie\nxie\nling\nzhuo\nxuan\nju\ntan\n"
     "pao\njiong\npao\ntai\ntai\nbing\nyang\ntong\nshan\nzhu\nzha\ndian\nwei\nshi\nlian\nchi\nhuang\nzhou\n"
     "hu\nshuo\nlan\nting\njiao\nxu\nheng\nquan\nlie\nhuan\nyang\nxiu\nxiu\nxian\nyin\nwu\nzhou\nyao\nshi\n"
     "wei\ntong\nmie\nzai\nkai\nhong\nlao\nxia\nzhu\nxuan\nzheng\npo\nyan\nhui\nguang\nche\nhui\nkao\nju\n"
     "fan\nshao\nye\nhui\n"},
    {0x70EB, "tang\njin\nre\nlie\nxi\nfu\njiong\nxie\npu\nting\nzhuo\nting\nwan\nhai\npeng\nlang\nyan\nxu\nfeng\nchi\n"
     "rong\nhu\nxi\nshu\nhe\nxun\nku\njuan\nxiao\nxi\nyan\nhan\nzhuang\njun\ndi\nxie\nji\nwu\nyan\nlu\nhan\n"
     "yan\nhuan\nmen\nju\ndao\nbei\nfen\nlin\nkun\nhun\ntun\nxi\ncui\nwu\nhong\nchao\nfu\nwo\njiao\ncong\n"
     "feng\nping\nqiong\nruo\nxi\nqiong\nxin\nchao\nyan\nyan\nyi\njue\nyu\ngang\nran\npi\nxiong\ngang\nsheng\n"
     "chang\nshao\nxiong\nnian\ngeng\nwei\nchen\nhe\nkui\nzhong\nduan\nxia\nhui\nfeng\nlian\nxuan\nxing\n"
     "huang\njiao\njian\nbi\nying\nzhu\nwei\ntuan\nshan\nxi\nnuan\nnuan\nchan\nyan\njiong\njiong\nyu\nmei\n"
     "sha\nwei\nzha\njin\nqiong\nrou\nmei\nhuan\nxu\nzhao\nwei\nfan\nqiu\nsui\nyang\nlie\nzhu\njie\nzao\ngua\n"
     "bao\nhu\nyun\nnan\nshi\nliang\nbian\ngou\ntui\ntang\nchao\nshan\nen\nbo\nhuang\nxie\nxi\nwu\nxi\nyun\n"
     "he\nhe\nxi\nyun\nxiong\nnai\nshan\nqiong\nyao\nxun\nmi\nlian\nying\nwu\nrong\ngong\nyan\nqiang\nliu\n"
     "xi\nbi\nbiao\ncong\nlu\njian\nshu\nyi\nlou\npeng\nsui\nyi\nteng\njue\nzong\nyun\nhu\nyi\nzhi\nao\nwei\n"
     "liu\nhan\nou\nre\njiong\nman\nkun\nshang\ncuan\nzeng\njian\nxi\nxi\nxi\nyi\nxiao\nchi\nhuang\nchan\nye\n"
     "tan\nran\nyan\nxun\nqiao\njun\ndeng\ndun\nshen\njiao\nfen\nsi\nliao\nyu\nlin\ntong\nshao\nfen\nfan\n"
     "yan\nxun\nlan\nmei\ntang\nyi\njiong\nmen\njing\njiao\nying\nyu\nyi\nxue\nlan\ntai\nzao\ncan\nsui\nxi\n"
     "que\nzong\nlian\nhui\nzhu\nxie\nling\nwei\nyi\nxie\nzhao\nhui\nda\nnong\nlan\nru\nxian\nhe\nxun\njin\n"
     "chou\ndao\nyao\nhe\nlan\nbiao\nrong\nli\nmo\nbao\nruo\nlu\nla\nao\nxun\nkuang\nshuo\nliao\nli\nlu\njue\n"
     "liao\nyan\nxi\nxie\nlong\nye\ncan\nrang\nyue\nlan\ncong\njue\nchong\nguan\nju\nche\nmi\ntang\nlan\nzhu\n"
     "lan\nling\ncuan\nyu\nzhao\nzhao\npa\nzheng\npao\ncheng\nyuan\nai\nwei\nhan\njue\njue\nfu\nye\nba\ndie\n"
     "ye\nyao\nzu\nshuang\ner\npan\nchuang\nke\nzang\ndie\nqiang\nyong\nqiang\npian\nban\npan\nchao\njian\n"
     "pai\ndu\nchuang\nyu\nzha\nbian\ndie\nbang\nbo\nchuang\nyou\nyou\ndu\nya\ncheng\nniu\nniu\npin\njiu\n"
     "mou\nta\nmu\nlao\nren\nmang\nfang\nmao\nmu\ngang\nwu\nyan\nge\nbei\nsi\njian\ngu\nyou\nge\nsheng\nmu\n"
     "di\nqian\nquan\nquan\nzi\nte\nxi\nmang\nkeng\nqian\nwu\ngu\nxi\nli\nli\npou\nji\ngang\nzhi\nben\nquan\n"
     "chun\ndu\nju\njia\njian\nfeng\npian\nke\nju\nkao\nchu\nxi\nbei\nluo\njie\nma\nsan\nwei\nmao\ndun\ntong\n"
     "qiao\njiang\nxi\nli\ndu\nlie\npai\npiao\nbo\nxi\nchou\nwei\nkui\nchou\nquan\nquan\nba\nfan\nqiu\nji\n"
     "chai\nzhuo\nan\nge\nzhuang\nguang\nma\nyou\nkang\nbo\nhou\nya\nyin\nhuan\nzhuang\nyun\nkuang\nniu\ndi\n"
     "kuang\nzhong\nmu\nbei\npi\nju\nyi\nsheng\npao\nxia\ntuo\nhu\nling\nfei\npi\nni\nyao\nyou\ngou\nxue\nju\n"
     "dan\nbo\nku\nxian\nning\nhuan\nhen\njiao\nhe\nzhao\nji\nxun\nshan\nta\nrong\nshou\ntong\nlao\ndu\nxia\n"
     "shi\nkuai\nzheng\nyu\nsun\nyu\nbi\nmang\nxi\njuan\nli\nxia\nyin\nsuan\nlang\nbei\nzhi\nyan\nsha\nli\n"
     "han\nxian\njing\npai\nfei\nxiao\nbai\nqi\nni\nbiao\nyin\nlai\nlie\njian\nqiang\nkun\nyan\nguo\nzong\n"
     "mi\nchang\nyi\nzhi\nzheng\nya\nmeng\ncai\ncu\nshe\nlie\ndian\nluo\nhu\nzong\ngui\nwei\nfeng\nwo\nyuan\n"
     "xing\nzhu\nmao\nwei\nchuan\nxian\ntuan\nya\nnao\nxie\njia\nhou\nbian\nyou\nyou\nmei\ncha\nyao\nsun\nbo\n"
     "ming\nhua\nyuan\nsou\nma\nyuan\ndai\nyu\nshi\nhao\nqiang\nyi\nzhen\ncang\nhao\nman\njing\njiang\nmo\n"
     "zhang\nchan\nao\nao\nhao\ncui\nben\njue\nbi\nbi\nhuang\npu\nlin\nxu\ntong\nyao\nliao\nshuo\nxiao\nshou\n"
     "dun\njiao\nge\njuan\ndu\nhui\nkuai\nxian\nxie\nta\nxian\nxun\nning\nbian\nhuo\nnou\nmeng\nlie\nnao\n"
     "guang\nshou\nlu\nta\nxian\nmi\nrang\nhuan\nnao\nluo\nxian\nqi\njue\nxuan\nmiao\nzi\nlu\nlu\nyu\nsu\n"
     "wang\nqiu\nga\nding\nle\nba\nji\nhong\ndi\nchuan\ngan\njiu\nyu\nqi\nyu\nchang\nma\nhong\nwu\nfu\nwen\n"
     "jie\nya\nbin\nbian\nbang\nyue\njue\nmen\njue\nwan\njian\nmei\ndan\npin\nwei\nhuan\nxian\nqiang\nling\n"
     "dai\nyi\nan\nping\ndian\nfu\nxuan\nxi\nbo\nci\ngou\njia\nshao\npo\nci\nke\nran\nsheng\nshen\nyi\nzu\n"
     "jia\nmin\nshan\nliu\nbi\nzhen\nzhen\njue\nfa\nlong\njin\njiao\njian\nli\nguang\nxian\nzhou\ngong\nyan\n"
     "xiu\nyang\nxu\nluo\nsu\nzhu\nqin\nyin\nxun\nbao\ner\nxiang\nyao\nxia\nhang\ngui\nchong\nxu\nban\npei\n"
     "lao\ndang\nying\nhui\nwen\ne\ncheng\ndi\nwu\nwu\ncheng\njun\nmei\nbei\nting\nxian\nchu\nhan\nxuan\nyan\n"
     "qiu\nxuan\nlang\nli\nxiu\nfu\nliu\nya\nxi\nling\nli\njin\nlian\nsuo\nsuo\nfeng\nwan\ndian\npin\nzhan\n"
     "se\nmin\nyu\nju\nchen\nlai\nmin\nsheng\nwei\ntian\nchu\nzuo\nbeng\ncheng\nhu\nqi\ne\nkun\nchang\nqi\n"
     "beng\nwan\nlu\ncong\nguan\nyan\ndiao\nbei\nlin\nqin\npi\npa\nque\nzhuo\nqin\nfa\njin\nqiong\ndu\njie\n"
     "hun\nyu\nmao\nmei\nchun\nxuan\nti\nxing\ndai\nrou\nmin\njian\nwei\nruan\nhuan\nxie\nchuan\njian\nzhuan\n"
     "chang\nlian\nquan\nxia\nduan\nyuan\nya\nnao\nhu\nying\nyu\nhuang\nrui\nse\nliu\nshi\nrong\nsuo\nyao\n"
     "wen\nwu\nzhen\njin\nying\nma\ntao\nliu\ntang\nli\nlang\ngui\nzhen\nqiang\ncuo\njue\nzhao\nyao\nai\nbin\n"
     "shu\nchang\nkun\nzhuan\ncong\njin\nyi\ncui\ncong\nqi\nli\njing\nsuo\nqiu\nxuan\nao\nlian\nmen\nzhang\n"
     "yin\nye\nying\nwei\nlu\nwu\ndeng\nxiu\nzeng\nxun\nqu\ndang\nlin\nliao\nqiong\nsu\nhuang\ngui\npu\njing\n"
     "fan\njin\nliu\nji\nhui\njing\nai\nbi\ncan\nqu\nzao\ndang\njiao\ngun\ntan\nhui\nhuan\nse\nsui\ntian\n"
     "chu\nyu\njin\nlu\nbin\nshu\nwen\nzui\nlan\nxi\nzi\nxuan\nruan\nwo\ngai\nlei\ndu\nli\nzhi\nrou\nli\nzan\n"
     "qiong\nti\ngui\nsui\nla\nlong\nlu\nli\nzan\nlan\nying\nmi\nxiang\nqiong\nguan\ndao\nzan\nhuan\ngua\nbo\n"
     "die\nbo\nhu\nzhi\npiao\nban\nrang\nli\nwa\n"},
    {0x74E8, "xiang\nqian\nban\npen\nfang\ndan\nweng\nou\n"},
    {0x74F2, "wa\nhu\nling\nyi\nping\nci\nbai\njuan\nchang\nchi\n"},
    {0x74FD, "dang\nmeng\nbu\nzhui\nping\nbian\nzhou\nzhen\n"},
    {0x7506, "ci\nying\nqi\nxian\nlou\ndi\nou\nmeng\nzhuan\nbeng\nlin\nzeng\nwu\npi\ndan\nweng\nying\nyan\ngan\ndai\n"
     "shen\ntian\ntian\nhan\nchang\nsheng\nqing\nshen\nchan\nchan\nrui\nsheng\nsu\nshen\nyong\nshuai\nlu\nfu\n"
     "yong\nbeng\nfeng\nning\ntian\nyou\njia\nshen\nzha\ndian\nfu\nnan\ndian\nping\nting\nhua\nting\nzhen\n"
     "zai\nmeng\nbi\nbi\nliu\nxun\nliu\nchang\nmu\nyun\nfan\nfu\ngeng\ntian\njie\njie\nquan\nwei\nfu\ntian\n"
     "mu\nduo\npan\njiang\nwa\nda\nnan\nliu\nben\nzhen\nchu\nmu\nmu\nce\ntian\ngai\nbi\nda\nzhi\nlue\nqi\n"
     "lue\npan\nyi\nfan\nhua\nshe\nyu\nmu\njun\nyi\nliu\nshe\ndie\nchou\nhua\ndang\nzhui\nji\nwan\njiang\n"
     "cheng\nchang\ntun\nlei\nji\ncha\nliu\ndie\ntuan\nlin\njiang\njiang\nchou\npi\ndie\ndie\npi\njie\ndan\n"
     "shu\nshu\nzhi\nyi\nne\nnai\nding\nbi\njie\nliao\ngang\nge\njiu\nzhou\nxia\nshan\nxu\nnue\nli\nyang\n"
     "chen\nyou\nba\njie\njue\nqi\nxia\ncui\nbi\nyi\nli\nzong\nchuang\nfeng\nzhu\npao\npi\ngan\nke\nci\nxue\n"
     "zhi\ndan\nzhen\nfa\nzhi\nteng\nju\nji\nfei\nju\nshan\njia\nxuan\nzha\nbing\nnie\nzheng\nyong\njing\n"
     "quan\nteng\ntong\nyi\njie\nwei\nhui\ntan\nyang\nchi\nzhi\nhen\nya\nmei\ndou\njing\nxiao\ntong\ntu\n"
     "mang\npi\nxiao\nsuan\nfu\nli\nzhi\ncuo\nduo\nwu\nsha\nlao\nshou\nhuan\nxian\nyi\nbeng\nzhang\nguan\n"
     "tan\nfei\nma\nlin\nchi\nji\ntian\nan\nchi\nbi\nbi\nmin\ngu\ndui\ne\nwei\nyu\ncui\nya\nzhu\ncu\ndan\n"
     "shen\nzhong\nchi\nyu\nhou\nfeng\nla\nyang\nchen\ntu\nyu\nguo\nwen\nhuan\nku\njia\nyin\nyi\nlou\nsao\n"
     "jue\nchi\nxi\nguan\nyi\nwen\nji\nchuang\nban\nhui\nliu\nchai\nshou\nnue\ndian\nda\nbie\ntan\nzhang\n"
     "biao\nshen\ncu\nluo\nyi\nzong\nchou\nzhang\nzhai\nsou\nse\nque\ndiao\nlou\nlou\nmo\nqin\nyin\nying\n"
     "huang\nfu\nliao\nlong\nqiao\nliu\nlao\nxian\nfei\ndan\nyin\nhe\nai\nban\nxian\nguan\ngui\nnong\nyu\n"
     "wei\nyi\nyong\npi\nlei\nli\nshu\ndan\nlin\ndian\nlin\nlai\nbie\nji\nchi\nyang\nxuan\njie\nzheng\nme\n"
     "li\nhuo\nlai\nji\ndian\nxuan\nying\nyin\nqu\nyong\ntan\ndian\nluo\nluan\nluan\nbo\nbo\ngui\nba\nfa\n"
     "deng\nfa\nbai\nbai\nqie\nji\nzao\nzao\nmao\nde\npa\njie\nhuang\ngui\nci\nling\ngao\nmo\nji\njiao\npeng\n"
     "gao\nai\ne\nhao\nhan\nbi\nwan\nchou\nqian\nxi\nai\nxiao\nhao\nhuang\nhao\nze\ncui\nhao\nxiao\nye\npo\n"
     "hao\njiao\nai\nxing\nhuang\nli\npiao\nhe\njiao\npi\ngan\npao\nzhou\njun\nqiu\ncun\nque\nzha\ngu\njun\n"
     "jun\nzhou\nzha\ngu\nzhao\ndu\nmin\nqi\nying\nyu\nbei\nzhao\nzhong\npen\nhe\nying\nhe\nyi\nbo\nwan\nhe\n"
     "ang\nzhan\nyan\njian\nhe\nyu\nkui\nfan\ngai\ndao\npan\nfu\nqiu\nsheng\ndao\nlu\nzhan\nmeng\nli\njin\n"
     "xu\njian\npan\nguan\nan\nlu\nxu\nzhou\ndang\nan\ngu\nli\nmu\nding\ngan\nxu\nmang\nwang\nzhi\nqi\nyuan\n"
     "tian\nxiang\ndun\nxin\nxi\npan\nfeng\ndun\nmin\nming\nsheng\nshi\nyun\nmian\npan\nfang\nmiao\ndan\nmei\n"
     "mao\nkan\nxian\nkou\nshi\nyang\nzheng\nyao\nshen\nhuo\nda\nzhen\nkuang\nju\nshen\nyi\nsheng\nmei\nmo\n"
     "zhu\nzhen\nzhen\nmian\nshi\nyuan\ndie\nni\nzi\nzi\nchao\nzha\nxuan\nbing\nmi\nlong\nsui\ntong\nmi\ndie\n"
     "di\nne\nming\nxuan\nchi\nkuang\njuan\nmou\nzhen\ntiao\nyang\nyan\nmo\nzhong\nmo\nzhe\nzheng\nmei\nsuo\n"
     "shao\nhan\nhuan\ndi\ncheng\ncuo\njuan\ne\nman\nxian\nxi\nkun\nlai\njian\nshan\ntian\ngun\nwan\nleng\n"
     "shi\nqiong\nlie\nya\njing\nzheng\nli\nlai\nsui\njuan\nshui\nsui\ndu\nbi\npi\nmu\nhun\nni\nlu\nyi\njie\n"
     "cai\nzhou\nyu\nhun\nma\nxia\nxing\nhui\ngun\nzai\nchun\njian\nmei\ndu\nhou\nxuan\ntian\nkui\ngao\nrui\n"
     "mao\nxu\nfa\nwo\nmiao\nchou\nkui\nmi\nweng\nkou\ndang\nchen\nke\nsou\nxia\nqiong\nmo\nming\nman\nshui\n"
     "ze\nzhang\nyi\ndiao\nkou\nmo\nshun\ncong\nlou\nchi\nman\npiao\ncheng\ngui\nmeng\nwan\nrun\npie\nxi\n"
     "qiao\npu\nzhu\ndeng\nshen\nshun\nliao\nche\nxian\nkan\nye\nxu\ntong\nmou\nlin\ngui\njian\nye\nai\nhui\n"
     "zhan\njian\ngu\nzhao\nqu\nmei\nchou\nsao\nning\nxun\nyao\nhuo\nmeng\nmian\npin\nmian\nlei\nkuang\njue\n"
     "xuan\nmian\nhuo\nlu\nmeng\nlong\nguan\nman\nxi\nchu\ntang\nkan\nzhu\nmao\njin\njin\nyu\nshuo\nze\njue\n"
     "shi\nyi\nshen\nzhi\nhou\nshen\nying\nju\nzhou\njiao\ncuo\nduan\nai\njiao\nzeng\nyue\nba\nshi\nding\nqi\n"
     "ji\nzi\ngan\nwu\nzhe\nku\ngang\nxi\nfan\nkuang\ndang\nma\nsha\ndan\njue\nli\nfu\nmin\ne\nhuo\nkang\n"
     "zhi\nqi\nkan\njie\nbin\ne\nya\npi\nzhe\nyan\nsui\nzhuan\nche\ndun\nwa\nyan\njin\nfeng\nfa\nmo\nzha\nju\n"
     "yu\nke\ntuo\ntuo\ndi\nzhai\nzhen\ne\nfu\nmu\nzhu\nla\nbian\nnu\nping\npeng\nling\npao\nle\npo\nbo\npo\n"
     "shen\nza\nai\nli\nlong\ntong\nyong\nli\nkuang\nchu\nkeng\nquan\nzhu\nkuang\ngui\ne\nnao\nqia\nlu\nwei\n"
     "ai\nge\nxian\nxing\nyan\ndong\npeng\nxi\nlao\nhong\nshuo\nxia\nqiao\nqing\nwei\nqiao\nyi\nkeng\nxiao\n"
     "que\nchan\nlang\nhong\nyu\nxiao\nxia\nmang\nluo\nyong\nche\nche\nwo\nliu\nying\nmang\nque\nyan\nsha\n"
     "kun\nyu\nchi\nhua\nlu\nchen\njian\nnue\nsong\nzhuo\nkeng\npeng\nyan\nzhui\nkong\ncheng\nqi\nzong\nqing\n"
     "lin\njun\nbo\nding\nmin\ndiao\njian\nhe\nlu\nai\nsui\nque\nleng\nbei\nyin\ndui\nwu\nqi\nlun\nwan\ndian\n"
     "nao\nbei\nqi\nchen\nruan\nyan\ndie\nding\ndu\ntuo\njie\nying\nbian\nke\nbi\nwei\nshuo\nzhen\nduan\nxia\n"
     "dang\nti\nnao\npeng\njian\ndi\ntan\ncha\ntian\nqi\ndun\nfeng\nxuan\nque\nque\nma\ngong\nnian\nsu\ne\n"
     "ci\nliu\nsi\ntang\nbang\nhua\npi\nwei\nsang\nlei\ncuo\ntian\nxia\nxi\nlian\npan\nwei\nyun\ndui\nzhe\n"
     "ke\nla\nzhuan\nyao\ngun\nzhuan\nchan\nqi\nao\npeng\nliu\nlu\nkan\nchuang\nchen\nyin\nlei\nbiao\nqi\nmo\n"
     "qi\ncui\nzong\nqing\nchuo\nlun\nji\nshan\nlao\nqu\nzeng\ndeng\njian\nxi\nlin\nding\ntan\nhuang\npan\n"
     "za\nqiao\ndi\nli\njian\njiao\nxi\nzhang\nqiao\ndun\njian\nyu\nzhui\nhe\nke\nze\nlei\njie\nchu\nye\nque\n"
     "dang\nyi\njiang\npi\npi\nyu\npin\ne\nai\nke\njian\nyu\nruan\nmeng\npao\nci\nbo\nyang\nma\nca\nxian\n"
     "kuang\nlei\nlei\nzhi\nli\nli\nfan\nque\npao\nying\nli\nlong\nlong\nmo\nbo\nshuang\nguan\nlan\nca\nyan\n"
     "shi\nshi\nli\nreng\nshe\nyue\nsi\nqi\nta\nma\nxie\nyao\nxian\nqi\nqi\nzhi\nbeng\ndui\nzhong\nren\nyi\n"
     "shi\nyou\nzhi\ntiao\nfu\nfu\nmi\nzu\nzhi\nsuan\nmei\nzuo\nqu\nhu\nzhu\nshen\nsui\nci\nchai\nmi\nlu\nyu\n"
     "xiang\nwu\ntiao\npiao\nzhu\ngui\nxia\nzhi\nji\ngao\nzhen\ngao\nshui\njin\nshen\ngai\nkun\ndi\ndao\nhuo\n"
     "tao\nqi\ngu\nguan\nzui\nling\nlu\nbing\njin\ndao\nzhi\nlu\nchan\nbi\nzhe\nhui\nyou\nxi\nyin\nzi\nhuo\n"
     "zhen\nfu\nyuan\nwu\nxian\nyang\nzhi\nyi\nmei\nsi\ndi\nbei\nzhuo\nzhen\nyong\nji\ngao\ntang\nsi\nma\nta\n"
     "fu\nxuan\nqi\nyu\nxi\nji\nsi\nchan\ndan\ngui\nsui\nli\nnong\nmi\ndao\nli\nrang\nyue\nti\nzan\nlei\nrou\n"
     "yu\nyu\nli\nxie\nqin\nhe\ntu\nxiu\nsi\nren\ntu\nzi\ncha\ngan\nyi\nxian\nbing\nnian\nqiu\nqiu\nzhong\n"
     "fen\nhao\nyun\nke\nmiao\nzhi\njing\nbi\nzhi\nyu\nmi\nku\nban\npi\nni\nli\nyou\nzu\npi\nbo\nling\nmo\n"
     "cheng\nnian\nqin\nyang\nzuo\nzhi\nzhi\nshu\nju\nzi\nhuo\nji\ncheng\ntong\nzhi\nhuo\nhe\nyin\nzi\nzhi\n"
     "jie\nren\ndu\nyi\nzhu\nhui\nnong\nfu\nxi\ngao\nlang\nfu\nxun\nshui\nlu\nkun\ngan\njing\nti\ncheng\ntu\n"
     "shao\nshui\nya\nlun\nlu\ngu\nzuo\nren\nzhun\nbang\nbai\nji\nzhi\nzhi\nkun\nleng\npeng\nke\nbing\nchou\n"
     "zui\nyu\nsu\nlue\nxiang\nyi\nxi\nbian\nji\nfu\npi\nnuo\njie\nzhong\nzong\nxu\ncheng\ndao\nwen\nxian\n"
     "zi\nyu\nji\nxu\nzhen\nzhi\ndao\njia\nji\ngao\ngao\ngu\nrong\nsui\nrong\nji\nkang\nmu\ncan\nmei\nzhi\n"
     "ji\nlu\nsu\nji\nying\nwen\nqiu\nse\nhe\nyi\nhuang\nqie\nji\nsui\nxiao\npu\njiao\nzhuo\nzhong\nzui\nlu\n"
     "sui\nnong\nse\nhui\nrang\nnuo\nyu\npin\nji\ntui\nwen\ncheng\nhuo\nkuang\nlu\nbiao\nse\nrang\nzhuo\nli\n"
     "cuan\nxue\nwa\njiu\nqiong\nxi\nqiong\nkong\nyu\nshen\njing\nyao\nchuan\nzhun\ntu\nlao\nqie\nzhai\nyao\n"
     "bian\nbao\nyao\nbing\nwa\nzhu\njiao\nqiao\ndiao\nwu\ngui\nyao\nzhi\nchuang\nyao\ntiao\njiao\nchuang\n"
     "jiong\nxiao\ncheng\nkou\ncuan\nwo\ndan\nku\nke\nzhuo\nxu\nsu\nguan\nkui\ndou\nzhuo\nxun\nwo\nwa\nya\n"
     "yu\nju\nqiong\nyao\nyao\ntiao\nchao\nyu\ntian\ndiao\nju\nliao\nxi\nwu\nkui\nchuang\nzhao\nkuan\nkuan\n"
     "long\ncheng\ncui\nliao\nzao\ncuan\nqiao\nqiong\ndou\nzao\nlong\nqie\nli\nchu\nshi\nfu\nqian\nchu\nhong\n"
     "qi\nhao\nsheng\nfen\nshu\nmiao\nqu\nzhan\nzhu\nling\nlong\nbing\njing\njing\nzhang\nbai\nsi\njun\nhong\n"
     "tong\nsong\njing\ndiao\nyi\nshu\njing\nqu\njie\nping\nduan\nli\nzhuan\nceng\ndeng\ncun\nwai\njing\nkan\n"
     "jing\nzhu\nzhu\nle\npeng\nyu\nchi\ngan\nmang\nzhu\nwan\ndu\nji\njiao\nba\nsuan\nji\nqin\nzhao\nsun\nya\n"
     "zhui\nyuan\nhu\nhang\nxiao\ncen\nbi\nbi\njian\nyi\ndong\nshan\nsheng\nda\ndi\nzhu\nna\nchi\ngu\nli\n"
     "qie\nmin\nbao\ntiao\nsi\nfu\nce\nben\nfa\nda\nzi\ndi\nling\nze\nnu\nfu\ngou\nfan\njia\ngan\nfan\nshi\n"
     "mao\npo\nti\njian\nqiong\nlong\nmin\nbian\nluo\ngui\nqu\nchi\nyin\nyao\nxian\nbi\nqiong\nkuo\ndeng\n"
     "xiao\njin\nquan\nsun\nru\nfa\nkuang\nzhu\ntong\nji\nda\nhang\nce\nzhong\nkou\nlai\nbi\nshai\ndang\n"
     "zheng\nce\nfu\nyun\ntu\npa\nli\nlang\nju\nguan\njian\nhan\ntong\nxia\nzhi\ncheng\nsuan\nshi\nzhu\nzuo\n"
     "xiao\nshao\nting\nce\nyan\ngao\nkuai\ngan\nchou\nkuang\ngang\nyun\nou\nqian\nxiao\njian\npou\nlai\nzou\n"
     "bi\nbi\nbi\nge\ntai\nguai\nyu\njian\ndao\ngu\nchi\nzheng\nqing\nsha\nzhou\nlu\nbo\nji\nlin\nsuan\njun\n"
     "fu\nzha\ngu\nkong\nqian\nqian\njun\nchui\nguan\nyuan\nce\nzu\nbo\nze\nqie\ntuo\nluo\ndan\nxiao\nruo\n"
     "jian\nxuan\nbian\nsun\nxiang\nxian\nping\nzhen\nxing\nhu\nyi\nzhu\nyue\nchun\nlu\nwu\ndong\nshuo\nji\n"
     "jie\nhuang\nxing\nmei\nfan\nchuan\nzhuan\npian\nfeng\nzhu\nhuang\nqie\nhou\nqiu\nmiao\nqian\ngu\nkui\n"
     "shi\nlou\nyun\nhe\ntang\nyue\nchou\ngao\nfei\nruo\nzheng\ngou\nnie\nqian\nxiao\ncuan\nlong\npeng\ndu\n"
     "li\nbi\nzhuo\nchu\nshai\nchi\nzhu\nqiang\nlong\nlan\njian\nbu\nli\nhui\nbi\ndi\ncong\nyan\npeng\ncan\n"
     "zhuan\npi\npiao\ndou\nyu\nmie\ntuan\nze\nshai\ngui\nyi\nhu\nchan\nkou\ncu\nping\nzao\nji\ngui\nsu\nlou\n"
     "ce\nlu\nnian\nsuo\ncuan\ndiao\nsuo\nle\nduan\nliang\nxiao\nbo\nmi\nshai\ndang\nliao\ndan\ndian\nfu\n"
     "jian\nmin\nkui\ndai\njiao\ndeng\nhuang\nsun\nlao\nzan\nxiao\nlu\nshi\nzan\nqi\npai\nqi\npai\ngan\nju\n"
     "lu\nlu\nyan\nbo\ndang\nsai\nzhua\ngou\nqian\nlian\nbu\nzhou\nlai\nshi\nlan\nkui\nyu\nyue\nhao\nzhen\n"
     "tai\nti\nnie\nchou\nji\nyi\nqi\nteng\nzhuan\nzhou\nfan\nsou\nzhou\nqian\nzhuo\nteng\nlu\nlu\njian\ntuo\n"
     "ying\nyu\nlai\nlong\nqie\nlian\nlan\nqian\nyue\nzhong\nqu\nlian\nbian\nduan\nzuan\nli\nsi\nluo\nying\n"
     "yue\nzhuo\nyu\nmi\ndi\nfan\nshen\nzhe\nshen\nnu\nhe\nlei\nxian\nzi\nni\ncun\nzhang\nqian\nzhai\nbi\n"
     "ban\nwu\nsha\nkang\nrou\nfen\nbi\ncui\nyin\nzhe\nmi\ntai\nhu\nba\nli\ngan\nju\npo\nmo\ncu\nzhan\nzhou\n"
     "chi\nsu\ntiao\nli\nxi\nsu\nhong\ntong\nzi\nce\nyue\nzhou\nlin\nzhuang\nbai\nlao\nfen\ner\nqu\nhe\n"
     "liang\nxian\nfu\nliang\ncan\njing\nli\nyue\nlu\nju\nqi\ncui\nbai\nzhang\nlin\nzong\njing\nguo\nhua\n"
     "san\nsan\ntang\nbian\nrou\nmian\nhou\nxu\nzong\nhu\njian\nzan\nci\nli\nxie\nfu\nnuo\nbei\ngu\nxiu\ngao\n"
     "tang\nqiu\njia\ncao\nzhuang\ntang\nmi\nsan\nfen\nzao\nkang\njiang\nmo\nsan\nsan\nnuo\nxi\nliang\njiang\n"
     "kuai\nbo\nhuan\nshu\nzong\nxian\nnuo\ntuan\nnie\nli\nzuo\ndi\nnie\ntiao\nlan\nmi\nsi\njiu\nxi\ngong\n"
     "zheng\njiu\nyou\nji\ncha\nzhou\nxun\nyue\nhong\nyu\nhe\nwan\nren\nwen\nwen\nqiu\nna\nzi\ntou\nniu\nfou\n"
     "ji\nshu\nchun\npi\nzhen\nsha\nhong\nzhi\nji\nfen\nyun\nren\ndan\njin\nsu\nfang\nsuo\ncui\njiu\nza\nba\n"
     "jin\nfu\nzhi\nqi\nzi\nchou\nhong\nza\nlei\nxi\nfu\nxie\nshen\nbo\nzhu\nqu\nling\nzhu\nshao\ngan\nyang\n"
     "fu\ntuo\nzhen\ndai\nchu\nshi\nzhong\nxian\nzu\njiong\nban\nqu\nmo\nshu\nzui\nkuang\njing\nren\nhang\n"
     "xie\njie\nzhu\nchou\ngua\nbai\njue\nkuang\nhu\nci\nhuan\ngeng\ntao\njie\nku\njiao\nquan\ngai\nluo\n"
     "xuan\nbeng\nxian\nfu\ngei\ndong\nrong\ntiao\nyin\nlei\nxie\njuan\nxu\ngai\ndie\ntong\nsi\njiang\nxiang\n"
     "hui\njue\nzhi\njian\njuan\nchi\nmian\nzhen\nlu\ncheng\nqiu\nshu\nbang\ntong\nxiao\nhuan\nqin\ngeng\n"
     "xiu\nti\ntou\nxie\nhong\nxi\nfu\nting\nsui\ndui\nkun\nfu\njing\nhu\nzhi\nyan\njiong\nfeng\nji\nxu\nren\n"
     "zong\nchen\nduo\nli\nlu\nliang\nchou\nquan\nshao\nqi\nqi\nzhun\nqi\nwan\nqian\nxian\nshou\nwei\nqi\n"
     "tao\nwan\ngang\nwang\nbeng\nzhui\ncai\nguo\ncui\nlun\nliu\nqi\nzhan\nbi\nchuo\nling\nmian\nqi\nqie\n"
     "tian\nzong\ngun\nzou\nxi\nzi\nxing\nliang\njin\nfei\nrui\nmin\nyu\nzong\nfan\nlu\nxu\nying\nshang\nqi\n"
     "xu\nxiang\njian\nke\nxian\nruan\nmian\nji\nduan\nchong\ndi\nmin\nmiao\nyuan\nxie\nbao\nsi\nqiu\nbian\n"
     "huan\ngeng\ncong\nmian\nwei\nfu\nwei\ntou\ngou\nmiao\nxie\nlian\nzong\nbian\nyun\nyin\nti\ngua\nzhi\n"
     "yun\ncheng\nchan\ndai\nxia\nyuan\nzong\nxu\nsheng\nwei\ngeng\nxuan\nying\njin\nyi\nzhui\nni\nbang\ngu\n"
     "pan\nzhou\njian\nci\nquan\nshuang\nyun\nxia\ncui\nxi\nrong\ntao\nfu\nyun\nchen\ngao\nru\nhu\nzai\nteng\n"
     "xian\nsu\nzhen\nzong\ntao\nhuang\ncai\nbi\nfeng\ncu\nli\nsuo\nyan\nxi\nzong\nlei\njuan\nqian\nman\nzhi\n"
     "lu\nmu\npiao\nlian\nmi\nxuan\nzong\nji\nshan\nsui\nfan\nlu\nbeng\nyi\nsao\nmou\nyao\nqiang\nhun\nxian\n"
     "ji\nsha\nxiu\nran\nxuan\nsui\nqiao\nzeng\nzuo\nzhi\nshan\nsan\nlin\nyu\nfan\nliao\nchuo\nzun\njian\n"
     "rao\nchan\nrui\nxiu\nhui\nhua\nzuan\nxi\nqiang\nyun\nda\nsheng\nhui\nxi\nse\njian\njiang\nhuan\nzao\n"
     "cong\nxie\njiao\nbi\ndan\nyi\nnong\nsui\nyi\nshai\nxu\nji\nbin\nqian\nlan\npu\nxun\nzuan\nqi\npeng\n"
     "yao\nmo\nlei\nxie\nzuan\nkuang\nyou\nxu\nlei\nxian\nchan\njiao\nlu\nchan\nying\ncai\nrang\nxian\nzui\n"
     "zuan\nluo\nli\ndao\nlan\nlei\nlian\nsi\njiu\nyu\nhong\nzhou\nxian\nge\nyue\nji\nwan\nkuang\nji\nren\n"
     "wei\nyun\nhong\nchun\npi\nsha\ngang\nna\nren\nzong\nlun\nfen\nzhi\nwen\nfang\nzhu\nzhen\nniu\nshu\n"
     "xian\ngan\nxie\nfu\nlian\nzu\nshen\nxi\nzhi\nzhong\nzhou\nban\nfu\nchu\nshao\nyi\njing\ndai\nbang\n"
     "rong\njie\nku\nrao\ndie\nhang\nhui\ngei\nxuan\njiang\nluo\njue\njiao\ntong\ngeng\nxiao\njuan\nxiu\nxi\n"
     "sui\ntao\nji\nti\nji\nxu\nling\nying\nxu\nqi\nfei\nchuo\nshang\ngun\nsheng\nwei\nmian\nshou\nbeng\n"
     "chou\ntao\nliu\nquan\nzong\nzhan\nwan\nlu\nzhui\nzi\nke\nxiang\njian\nmian\nlan\nti\nmiao\nji\nyun\n"
     "hui\nsi\nduo\nduan\nbian\nxian\ngou\nzhui\nhuan\ndi\nlu\nbian\nmin\nyuan\njin\nfu\nru\nzhen\nfeng\ncui\n"
     "gao\nchan\nli\nyi\njian\nbin\npiao\nman\nlei\nying\nsuo\nmou\nsao\nxie\nliao\nshan\nzeng\njiang\nqian\n"
     "qiao\nhuan\njiao\nzuan\nfou\nxie\ngang\nfou\nque\nfou\nqi\nbo\nping\nxiang\nzhao\ngang\nying\nying\n"
     "qing\nxia\nguan\nzun\ntan\ncheng\nqi\nweng\nying\nlei\ntan\nlu\nguan\nwang\nwang\ngang\nwang\nhan\nluo\n"
     "luo\nfu\nshen\nfa\ngu\nzhu\nju\nmao\ngu\nmin\ngang\nba\ngua\nti\njuan\nfu\nshen\nyan\nzhao\nzui\ngua\n"
     "zhuo\nyu\nzhi\nan\nfa\nlan\nshu\nsi\npi\nma\nliu\nba\nfa\nli\nchao\nwei\nbi\nji\nzeng\nchong\nliu\nji\n"
     "juan\nmi\nzhao\nluo\npi\nji\nji\nluan\nyang\nmi\nqiang\nda\nmei\nyang\nyou\nyou\nfen\nba\ngao\nyang\n"
     "gu\nqiang\nzang\ngao\nling\nyi\nzhu\ndi\nxiu\nqiang\nyi\nxian\nrong\nqun\nqun\nqiang\nhuan\nsuo\nxian\n"
     "yi\nyang\nqiang\nqian\nyu\ngeng\njie\ntang\nyuan\nxi\nfan\nshan\nfen\nshan\nlian\nlei\ngeng\nnou\n"
     "qiang\nchan\nyu\ngong\nyi\nchong\nweng\nfen\nhong\nchi\nchi\ncui\nfu\nxia\nben\nyi\nla\nyi\npi\nling\n"
     "liu\nzhi\nqu\nxi\nxie\nxiang\nxi\nxi\nke\nqiao\nhui\nhui\nxiao\nsha\nhong\njiang\ndi\ncui\nfei\ndao\n"
     "sha\nchi\nzhu\njian\nxuan\nchi\npian\nzong\nwan\nhui\nhou\nhe\nhe\nhan\nao\npiao\nyi\nlian\nhou\nao\n"
     "lin\npen\nqiao\nao\nfan\nyi\nhui\nxuan\ndao\nyao\nlao\nlao\nkao\nmao\nzhe\nqi\ngou\ngou\ngou\ndie\ndie\n"
     "er\nshua\nruan\nnai\nnai\nduan\nlei\nting\nzi\ngeng\nchao\nhao\nyun\nba\npi\nyi\nsi\nqu\njia\nju\nhuo\n"
     "chu\nlao\nlun\nji\ntang\nou\nlou\nnou\njiang\npang\nzha\nlou\nji\nlao\nhuo\nyou\nmo\nhuai\ner\nyi\n"
     "ding\nye\nda\nsong\nqin\nyun\nchi\ndan\ndan\nhong\ngeng\nzhi\npan\nnie\ndan\nzhen\nche\nling\nzheng\n"
     "you\nwa\nliao\nlong\nzhi\nning\ntiao\ner\nya\ntie\ngua\nxu\nlian\nhao\nsheng\nlie\npin\njing\nju\nbi\n"
     "di\nguo\nwen\nxu\nping\ncong\nding\nni\nting\nju\ncong\nkui\nlian\nkui\ncong\nlian\nweng\nkui\nlian\n"
     "lian\ncong\nao\nsheng\nsong\nting\nkui\nnie\nzhi\ndan\nning\nqie\nni\nting\nting\nlong\nyu\nyu\nzhao\n"
     "si\nsu\nyi\nsu\nsi\nzhao\nzhao\nrou\nyi\nle\nji\nqiu\nken\ncao\nge\nbo\nhuan\nhuang\nchi\nren\nxiao\n"
     "ru\nzhou\nyuan\ndu\ngang\nrong\ngan\ncha\nwo\nchang\ngu\nzhi\nhan\nfu\nfei\nfen\npei\npang\njian\nfang\n"
     "zhun\nyou\nna\nang\nken\nran\ngong\nyu\nwen\nyao\nqi\npi\nqian\nxi\nxi\nfei\nken\njing\ntai\nshen\n"
     "zhong\nzhang\nxie\nshen\nwei\nzhou\ndie\ndan\nfei\nba\nbo\nqu\ntian\nbei\ngua\ntai\nzi\nfei\nzhi\nni\n"
     "ping\nzi\nfu\npang\nzhen\nxian\nzuo\npei\njia\nsheng\nzhi\nbao\nmu\nqu\nhu\nke\nchi\nyin\nxu\nyang\n"
     "long\ndong\nka\nlu\njing\nnu\nyan\npang\nkua\nyi\nguang\nhai\nge\ndong\nchi\njiao\nxiong\nxiong\ner\n"
     "an\nheng\npian\nneng\nzi\ngui\ncheng\ntiao\nzhi\ncui\nmei\nxie\ncui\nxie\nmai\nmai\nji\nxie\nnin\nkuai\n"
     "sa\nzang\nqi\nnao\nmi\nnong\nluan\nwan\nbo\nwen\nwan\nxiu\njiao\njing\nyou\nheng\ncuo\nlie\nshan\nting\n"
     "mei\nchun\nshen\nqian\nde\njuan\ncu\nxiu\nxin\ntuo\npao\ncheng\nnei\npu\ndou\ntuo\nniao\nnao\npi\ngu\n"
     "luo\nli\nlian\nzhang\ncui\njie\nliang\nshui\npi\nbiao\nlun\npian\nlei\nkui\nchui\ndan\ntian\nnei\njing\n"
     "nai\nla\nye\nyan\nren\nshen\nchuo\nfu\nfu\nju\nfei\nqiang\nwan\ndong\npi\nguo\nzong\nding\nwo\nmei\nni\n"
     "zhuan\nchi\ncou\nluo\nou\ndi\nan\nxing\nnao\nshu\nshuan\nnan\nyun\nzhong\nrou\ne\nsai\ntu\nyao\njian\n"
     "wei\njiao\nyu\njia\nduan\nbi\nchang\nfu\nxian\nni\nmian\nwa\nteng\ntui\nbang\nqian\nlu\nwa\nshou\ntang\n"
     "su\nzhui\nge\nyi\nbo\nliao\nji\npi\nxie\ngao\nlu\nbin\nou\nchang\nlu\nguo\npang\nchuai\nbiao\njiang\n"
     "fu\ntang\nmo\nxi\nzhuan\nlu\njiao\nying\nlu\nzhi\nxue\ncun\nlin\ntong\npeng\nni\nchuai\nliao\ncui\ngui\n"
     "xiao\nteng\nfan\nzhi\njiao\nshan\nhu\ncui\nrun\nxiang\nsui\nfen\nying\nshan\nzhua\ndan\nkuai\nnong\n"
     "tun\nlian\nbi\nyong\njue\nchu\nyi\njuan\nla\nlian\nsao\ntun\ngu\nqi\ncui\nbin\nxun\nnao\nwo\nzang\n"
     "xian\nbiao\nxing\nkuan\nla\nyan\nlu\nhuo\nza\nluo\nqu\nzang\nluan\nni\nza\nchen\nqian\nwo\nguang\nzang\n"
     "lin\nguang\nzi\njiao\nnie\nchou\nji\ngao\nchou\nmian\nnie\nzhi\nzhi\nge\njian\ndie\nzhi\nxiu\ntai\n"
     "zhen\njiu\nxian\nyu\ncha\nyao\nyu\nchong\nxi\nxi\njiu\nyu\nyu\nxing\nju\njiu\nxin\nshe\nshe\nshe\njiu\n"
     "shi\ntan\nshu\nshi\ntian\ntan\npu\npu\nguan\nhua\ntian\nchuan\nshun\nxia\nwu\nzhou\ndao\nchuan\nshan\n"
     "yi\nfan\npa\ntai\nfan\nban\nchuan\nhang\nfang\nban\nbi\nlu\nzhong\njian\ncang\nling\nzhu\nze\nduo\nbo\n"
     "xian\nge\nchuan\nxia\nlu\nqiong\npang\nxi\nkua\nfu\nzao\nfeng\nli\nshao\nyu\nlang\nting\nyu\nwei\nbo\n"
     "meng\nnian\nju\nhuang\nshou\nke\nbian\nmu\ndie\ndao\nbang\ncha\nyi\nsou\ncang\ncao\nlou\ndai\nxue\nyao\n"
     "chong\ndeng\ndang\nqiang\nlu\nyi\nji\njian\nhuo\nmeng\nqi\nlu\nlu\nchan\nshuang\ngen\nliang\njian\n"
     "jian\nse\nyan\nfu\nping\nyan\nyan\ncao\ncao\nyi\nle\nting\njiao\nai\nnai\ntiao\njiao\njie\npeng\nwan\n"
     "yi\nchai\nmian\nmi\ngan\nqian\nyu\nyu\nshao\nqiong\ndu\nhu\nqi\nmang\nzi\nhui\nsui\nzhi\nxiang\npi\nfu\n"
     "tun\nwei\nwu\nzhi\nqi\nshan\nwen\nqian\nren\nfu\nkou\njie\nlu\nxu\nji\nqin\nqi\nyan\nfen\nba\nrui\nxin\n"
     "ji\nhua\nhua\nfang\nwu\njue\ngou\nzhi\nyun\nqin\nao\nchu\nmao\nya\nfei\nreng\nhang\ncong\nyin\nyou\n"
     "bian\nyi\nqie\nwei\nli\npi\ne\nxian\nchang\ncang\nzhu\nsu\nti\nyuan\nran\nling\ntai\nshao\ndi\nmiao\n"
     "qing\nli\nyong\nke\nmu\nbei\nbao\ngou\nmin\nyi\nyi\nju\npie\nruo\nku\nning\nni\nbo\nbing\nshan\nxiu\n"
     "yao\nxian\nben\nhong\nying\nzha\ndong\nju\ndie\nnie\ngan\nhu\nping\nmei\nfu\nsheng\ngu\nbi\nwei\nfu\n"
     "zhuo\nmao\nfan\njia\nmao\nmao\nba\nci\nmo\nzi\nzhi\nchi\nji\njing\nlong\ncong\nniao\nyuan\nxue\nying\n"
     "qiong\nge\nming\nli\nrong\nyin\ngen\nqian\nchai\nchen\nyu\nhao\nzi\nlie\nwu\nji\ngui\nci\njian\nci\n"
     "gou\nguang\nmang\ncha\njiao\njiao\nfu\nyu\nzhu\nzi\njiang\nhui\nyin\ncha\nfa\nrong\nru\nchong\nmang\n"
     "tong\nzhong\nqian\nzhu\nxun\nhuan\nfu\nquan\ngai\nda\njing\nxing\nchuan\ncao\njing\ner\nan\nqiao\nchi\n"
     "ren\njian\nti\nhuang\nping\nli\njin\nlao\nshu\nzhuang\nda\njia\nrao\nbi\nce\nqiao\nhui\nji\ndang\nzi\n"
     "rong\nhun\nxing\nluo\nying\nxun\njin\nsun\nyin\nmai\nhong\nzhou\nyao\ndu\nwei\nli\ndou\nfu\nren\nyin\n"
     "he\nbi\nbu\nyun\ndi\ntu\nsui\nsui\ncheng\nchen\nwu\nbie\nxi\ngeng\nli\npu\nzhu\nmo\nli\nzhuang\nzuo\n"
     "tuo\nqiu\nsha\nsuo\nchen\npeng\nju\nmei\nmeng\nxing\njing\nche\nshen\njun\nyan\nting\nyou\ncuo\nguan\n"
     "han\nyou\ncuo\njia\nwang\nsu\nniu\nshao\nxian\nlang\nfu\ne\nmo\nwen\njie\nnan\nmu\nkan\nlai\nlian\nshi\n"
     "wo\ntu\nxian\nhuo\nyou\nying\nying\ngong\nchun\nmang\nmang\nci\nwan\njing\ndi\nqu\ndong\njian\nzou\ngu\n"
     "la\nlu\nju\nwei\njun\nnie\nkun\nhe\npu\nzai\ngao\nguo\nfu\nlun\nchang\nchou\nsong\nchui\nzhan\nmen\n"
     "cai\nba\nli\ntu\nbo\nhan\nbao\nqin\njuan\nxi\nqin\ndi\njie\npu\ndang\njin\nqiao\ntai\ngeng\nhua\ngu\n"
     "ling\nfei\nqin\nan\nwang\nbeng\nzhou\nyan\nju\njian\nlin\ntan\nshu\ntian\ndao\nhu\nqi\nhe\ncui\ntao\n"
     "chun\nbi\nchang\nhuan\nfei\nlai\nqi\nmeng\nping\nwei\ndan\nsha\nhuan\nyan\nyi\ntiao\nqi\nwan\nce\nnai\n"
     "zhen\ntuo\njiu\ntie\nluo\nbi\nyi\npan\nbo\npao\nding\nying\nying\nying\nxiao\nsa\nqiu\nke\nxiang\nwan\n"
     "yu\nyu\nfu\nlian\nxuan\nxuan\nnan\nce\nwo\nchun\nxiao\nyu\nbian\nmao\nan\ne\nluo\nying\nkuo\nkuo\n"
     "jiang\nmian\nzuo\nzuo\nzu\nbao\nrou\nxi\nye\nan\nqu\njian\nfu\nlu\njing\npen\nfeng\nhong\nhong\nhou\n"
     "yan\ntu\nzhe\nzi\nxiang\nren\nge\nqia\nqing\nmi\nhuang\nshen\npu\ngai\ndong\nzhou\njian\nwei\nbo\nwei\n"
     "pa\nji\nhu\nzang\njia\nduan\nyao\nsui\ncong\nquan\nwei\nzhen\nkui\nting\nhun\nxi\nshi\nqi\nlan\nzong\n"
     "yao\nyuan\nmei\nyun\nshu\ndi\nzhuan\nguan\nran\nxue\nchan\nkai\nkui\nhua\njiang\nlou\nwei\npai\nyou\n"
     "sou\nyin\nshi\nchun\nshi\nyun\nzhen\nlang\nru\nmeng\nli\nque\nsuan\nyuan\nli\nju\nxi\nbang\nchu\nxu\n"
     "tu\nliu\nhuo\ndian\nqian\nzu\npo\ncuo\nyuan\nchu\nyu\nkuai\npan\npu\npu\nna\nshuo\nxi\nfen\nyun\nzheng\n"
     "jian\nji\nruo\ncang\nen\nmi\nhao\nsun\nzhen\nming\nsou\nxu\nliu\nxi\ngu\nlang\nrong\nweng\ngai\ncuo\n"
     "shi\ntang\nluo\nru\nsuo\nxuan\nbei\nyao\ngui\nbi\nzong\ngun\nzuo\ntiao\nce\npei\nlan\ndan\nji\nli\n"
     "shen\nlang\nyu\nling\nying\nmo\ndiao\ntiao\nmao\ntong\nchu\npeng\nan\nlian\ncong\nxi\nping\nqiu\njin\n"
     "chun\njie\nwei\ntui\ncao\nyu\nyi\nzi\nliao\nbi\nlu\nxu\nbu\nzhang\nlei\nqiang\nman\nyan\nling\nji\n"
     "biao\ngun\nhan\ndi\nsu\nlu\nshe\nshang\ndi\nmie\nxun\nman\nbo\ndi\ncuo\nzhe\nshen\nxuan\nwei\nhu\nao\n"
     "mi\nlou\ncu\nzhong\ncai\npo\njiang\nmi\ncong\nniao\nhui\njuan\nyin\njian\nnian\nshu\nyin\nguo\nchen\n"
     "hu\nsha\nkou\nqian\nma\nzang\nze\nqiang\ndou\nlian\nlin\nkou\nai\nbi\nli\nwei\nji\nqian\nsheng\nfan\n"
     "meng\nou\nchan\ndian\nxun\njiao\nrui\nrui\nlei\nyu\nqiao\nchu\nhua\njian\nmai\nyun\nbao\nyou\nqu\nlu\n"
     "rao\nhui\ne\nti\nfei\njue\nzui\nfa\nru\nfen\nkui\nshun\nrui\nya\nxu\nfu\njue\ndang\nwu\ndong\nsi\nxiao\n"
     "xi\nlong\nwen\nshao\nqi\njian\nyun\nsun\nling\nyu\nxia\nweng\nji\nhong\nsi\nnong\nlei\nxuan\nyun\nyu\n"
     "xi\nhao\nbao\nhao\nai\nwei\nhui\nhui\nji\nci\nxiang\nwan\nmie\nyi\nleng\njiang\ncan\nshen\nqiang\nlian\n"
     "ke\nyuan\nda\nti\ntang\nxue\nbi\nzhan\nsun\nxian\nfan\nding\nxie\ngu\nxie\nshu\njian\nhao\nhong\nsa\n"
     "xin\nxun\nyao\nbai\nsou\nshu\nxun\ndui\npin\nwei\nning\nchou\nmai\nru\npiao\ntai\nji\nzao\nchen\nzhen\n"
     "er\nni\nying\ngao\ncong\nxiao\nqi\nfa\njian\nxu\nkui\nji\nbian\ndiao\nmi\nlan\njin\ncang\nmiao\nqiong\n"
     "qie\nxian\nliao\nou\nxian\nsu\nlu\nyi\nxu\nxie\nli\nyi\nla\nlei\njiao\ndi\nzhi\nbei\nteng\nyao\nmo\n"
     "huan\nbiao\nfan\nsou\ntan\ntui\nqiong\nqiao\nwei\nliu\nhui\nou\ngao\nyun\nbao\nli\nshu\nchu\nai\nlin\n"
     "zao\nxuan\nqin\nlai\nhuo\ntuo\nwu\nrui\nrui\nqi\nheng\nlu\nsu\ntui\nmeng\nyun\nping\nyu\nxun\nji\n"
     "jiong\nxuan\nmo\nqiu\nsu\njiong\npeng\nnie\nbo\nrang\nyi\nxian\nyu\nju\nlian\nlian\nyin\nqiang\nying\n"
     "long\ntou\nhua\nyue\nling\nqu\nyao\nfan\nmei\nhan\nkui\nlan\nji\ndang\nman\nlei\nlei\nhui\nfeng\nzhi\n"
     "wei\nkui\nzhan\nhuai\nli\nji\nmi\nlei\nhuai\nluo\nji\nkui\nlu\njian\nsa\nteng\nlei\nquan\nxiao\nyi\n"
     "luan\nmen\nbie\nhu\nhu\nlu\nnue\nlu\nsi\nxiao\nqian\nchu\nhu\nxu\ncuo\nfu\nxu\nxu\nlu\nhu\nyu\nhao\n"
     "jiao\nju\nguo\nbao\nyan\nzhan\nzhan\nkui\nbin\nxi\nshu\nchong\nqiu\ndiao\nji\nqiu\nding\nshi\nxia\njue\n"
     "zhe\nshe\nyu\nhan\nzi\nhong\nhui\nmeng\nge\nsui\nxia\nchai\nshi\nyi\nma\nxiang\nfang\ne\nba\nchi\nqian\n"
     "wen\nwen\nrui\nbang\npi\nyue\nyue\njun\nqi\ntong\nyin\nqi\ncan\nyuan\njue\nhui\nqin\nqi\nzhong\nya\n"
     "hao\nmu\nwang\nfen\nfen\nhang\ngong\nzao\nfu\nran\njie\nfu\nchi\ndou\nbao\nxian\nni\ndai\nqiu\nyou\n"
     "zha\nping\nchi\nyou\nhe\nhan\nju\nli\nfu\nran\nzha\ngou\npi\npi\nxian\nzhu\ndiao\nbie\nbing\ngu\nzhan\n"
     "qu\nshe\ntie\nling\ngu\ndan\ngu\nying\nli\ncheng\nqu\nmou\nge\nci\nhui\nhui\nmang\nfu\nyang\nwa\nlie\n"
     "zhu\nyi\nxian\nkuo\njiao\nli\nyi\nping\nqi\nha\nshe\nyi\nwang\nmo\nqiong\nqie\ngui\nqiong\nzhi\nman\n"
     "lao\nzhe\njia\nnao\nsi\nqi\nxing\njie\nqiu\nshao\nyong\njia\ntui\nche\nbei\ne\nhan\nshu\nxuan\nfeng\n"
     "shen\nshen\nfu\nxian\nzhe\nwu\nfu\nli\nlang\nbi\nchu\nyuan\nyou\njie\ndan\nyan\nting\ndian\ntui\nhui\n"
     "wo\nzhi\nsong\nfei\nju\nmi\nqi\nqi\nyu\njun\nla\nmeng\nqiang\nsi\nxi\nlun\nli\ndie\ntiao\ntao\nkun\n"
     "han\nhan\nyu\nbang\nfei\npi\nwei\ndun\nyi\nyuan\nsuo\nquan\nqian\nrui\nni\nqing\nwei\nliang\nguo\nwan\n"
     "dong\ne\nban\ndi\nwang\ncan\nyang\nying\nguo\nchan\nding\nla\nke\njie\nxie\nting\nmao\nxu\nmian\nyu\n"
     "jie\nshi\nxuan\nhuang\nyan\nbian\nrou\nwei\nfu\nyuan\nmei\nwei\nfu\nru\nxie\nyou\nqiu\nmao\nxia\nying\n"
     "shi\nchong\ntang\nzhu\nzong\nti\nfu\nyuan\nkui\nmeng\nla\ndu\nhu\nqiu\ndie\nli\nwo\nyun\nqu\nnan\nlou\n"
     "chun\nrong\nying\njiang\nban\nlang\npang\nsi\nxi\nci\nxi\nyuan\nweng\nlian\nsou\nban\nrong\nrong\nji\n"
     "wu\nxiu\nhan\nqin\nyi\nbi\nhua\ntang\nyi\ndu\nnai\nhe\nhu\ngui\nma\nming\nyi\nwen\nying\nte\nzhong\n"
     "cang\nsao\nqi\nman\ntiao\nshang\nshi\ncao\nchi\ndi\nao\nlu\nwei\nzhi\ntang\nchen\npiao\nqu\npi\nyu\n"
     "jian\nluo\nlou\nqin\nzhong\nyin\njiang\nshuai\nwen\nxiao\nwan\nzhe\nzhe\nma\nma\nguo\nliu\nmao\nxi\n"
     "cong\nli\nman\nxiao\nchang\nzhang\nmang\nxiang\nmo\nzui\nsi\nqiu\nte\nzhi\npeng\npeng\njiao\nqu\nbie\n"
     "liao\npan\ngui\nxi\nji\nzhuan\nhuang\nfei\nlao\njue\njue\nhui\nyin\nchan\njiao\nshan\nnao\nxiao\nwu\n"
     "chong\nxun\nsi\nchu\ncheng\ndang\nli\nxie\nshan\nyi\njing\nda\nchan\nqi\nci\nxiang\nshe\nluo\nqin\n"
     "ying\nchai\nli\nzei\nxuan\nlian\nzhu\nze\nxie\nmang\nxie\nqi\nrong\njian\nmeng\nhao\nru\nhuo\nzhuo\n"
     "jie\npin\nhe\nmie\nfan\nlei\njie\nla\nmin\nli\nchun\nli\nqiu\nnie\nlu\ndu\nxiao\nzhu\nlong\nli\nlong\n"
     "feng\nye\npi\nnang\ngu\njuan\nying\nshu\nxi\ncan\nqu\nquan\ndu\ncan\nman\nqu\njie\nzhu\nzhuo\nxue\n"
     "huang\nnu\npei\nnu\nxin\nzhong\nmai\ner\nka\nmie\nxi\nxing\nyan\nkan\nyuan\nqu\nling\nxuan\nshu\nxian\n"
     "tong\nxiang\njie\nxian\nya\nhu\nwei\ndao\nchong\nwei\ndao\nzhun\nheng\nqu\nyi\nyi\nbu\ngan\nyu\nbiao\n"
     "cha\nyi\nshan\nchen\nfu\ngun\nfen\nshuai\njie\nna\nzhong\ndan\nyi\nzhong\nzhong\njie\nzhi\nxie\nran\n"
     "zhi\nren\nqin\njin\njun\nyuan\nmei\nchai\nao\nniao\nhui\nran\njia\ntuo\nling\ndai\nbao\npao\nyao\nzuo\n"
     "bi\nshao\ntan\nju\nhe\nxue\nxiu\nzhen\nyi\npa\nbo\ndi\nwa\nfu\ngun\nzhi\nzhi\nran\npan\nyi\nmao\ntuo\n"
     "na\ngou\nxuan\nzhe\nqu\nbei\nyu\nxi\nmi\nbo\nbo\nfu\nchi\nchi\nku\nren\njiang\nqia\njian\nbo\njie\ner\n"
     "ge\nru\nzhu\ngui\nyin\ncai\nlie\nka\nxing\nzhuang\ndang\nxu\nkun\nken\nniao\nshu\njia\nkun\ncheng\nli\n"
     "juan\nshen\npou\nge\nyi\nyu\nzhen\nliu\nqiu\nqun\nji\nyi\nbu\nzhuang\nshui\nsha\nqun\nli\nlian\nlian\n"
     "ku\njian\nfou\nchan\nbi\nkun\ntao\nyuan\nling\nchi\nchang\nchou\nduo\nbiao\nliang\nshang\npei\npei\n"
     "fei\nyuan\nluo\nguo\nyan\ndu\nti\nzhi\nju\nyi\nqi\nguo\ngua\nken\nqi\nti\nti\nfu\nchong\nxie\nbian\n"
     "die\nkun\nduan\nxiu\nxiu\nhe\nyuan\nbao\nbao\nfu\nyu\ntuan\nyan\nhui\nbei\nchu\nlu\npao\ndan\nyun\nta\n"
     "gou\nda\nhuai\nrong\nyuan\nru\nnai\njiong\nsuo\nban\ntui\nchi\nsang\nniao\nying\njie\nqian\nhuai\nku\n"
     "lian\nlan\nli\nzhe\nshi\nlu\nyi\ndie\nxie\nxian\nwei\nbiao\ncao\nji\nqiang\nsen\nbao\nxiang\nbi\nfu\n"
     "jian\nzhuan\njian\ncui\nji\ndan\nza\nfan\nbo\nxiang\nxin\nbie\nrao\nman\nlan\nao\nze\ngui\ncao\nsui\n"
     "nong\nchan\nlian\nbi\njin\ndang\nshu\ntan\nbi\nlan\nfu\nru\nzhi\ndui\nshu\nwa\nshi\nbai\nxie\nbo\nchen\n"
     "lai\nlong\nxi\nxian\nlan\nzhe\ndai\nju\nzan\nshi\njian\npan\nyi\nlan\nya\nxi\nxi\nyao\nfeng\ntan\nfu\n"
     "fiao\nfu\nba\nhe\nji\nji\njian\nguan\nbian\nyan\ngui\njue\npian\nmao\nmi\nmi\nmie\nshi\nsi\nchan\nluo\n"
     "jue\nmi\ntiao\nlian\nyao\nzhi\njun\nxi\nshan\nwei\nxi\ntian\nyu\nlan\ne\ndu\nqin\npang\nji\nming\nying\n"
     "gou\nqu\nzhan\njin\nguan\ndeng\njian\nluo\nqu\njian\nwei\njue\nqu\nluo\nlan\nshen\ndi\nguan\njian\n"
     "guan\nyan\ngui\nmi\nshi\nchan\nlan\njue\nji\nxi\ndi\ntian\nyu\ngou\njin\nqu\njiao\nqiu\njin\ncu\njue\n"
     "zhi\nchao\nji\ngu\ndan\nzi\ndi\nshang\nhua\nquan\nge\nshi\njie\ngui\ngong\nchu\njie\nhun\nqiu\nxing\n"
     "su\nni\nji\nlu\nzhi\nzha\nbi\nxing\nhu\nshang\ngong\nzhi\nxue\nchu\nxi\nyi\nli\njue\nxi\nyan\nxi\nyan\n"
     "yan\nding\nfu\nqiu\nqiu\njiao\nhong\nji\nfan\nxun\ndiao\nhong\nchai\ntao\nxu\njie\nyi\nren\nxun\nyin\n"
     "shan\nqi\ntuo\nji\nxun\nyin\ne\nfen\nya\nyao\nsong\nshen\nyin\nxin\njue\nxiao\nne\nchen\nyou\nzhi\n"
     "xiong\nfang\nxin\nchao\nshe\nyan\nsa\nzhun\nxu\nyi\nyi\nsu\nchi\nhe\nshen\nhe\nxu\nzhen\nzhu\nzheng\n"
     "gou\nzi\nzi\nzhan\ngu\nfu\njian\ndie\nling\ndi\nyang\nli\nnao\npan\nzhou\ngan\nyi\nju\nyao\nzha\nyi\n"
     "yi\nqu\nzhao\nping\nbi\nxiong\nqu\nba\nda\nzu\ntao\nzhu\nci\nzhe\nyong\nxu\nxun\nyi\nhuang\nhe\nshi\n"
     "cha\nxiao\nshi\nhen\ncha\ngou\ngui\nquan\nhui\njie\nhua\ngai\nxiang\nwei\nshen\nzhou\ntong\nmi\nzhan\n"
     "ming\ne\nhui\nyan\nxiong\ngua\ner\nbing\ntiao\nyi\nlei\nzhu\nkuang\nkua\nwu\nyu\nteng\nji\nzhi\nren\n"
     "cu\nlang\ne\nkuang\nei\nshi\nting\ndan\nbei\nchan\nyou\nkeng\nqiao\nqin\nshua\nan\nyu\nxiao\ncheng\n"
     "jie\nxian\nwu\nwu\ngao\nsong\nbu\nhui\njing\nshuo\nzhen\nshuo\ndu\nhua\nchang\nshui\njie\nke\nqu\ncong\n"
     "xiao\nsui\nwang\nxian\nfei\nchi\nta\nyi\nni\nyin\ndiao\npi\nzhuo\nchan\nchen\nzhun\nji\nqi\ntan\nzhui\n"
     "wei\nju\nqing\ndong\nzheng\nze\nzou\nqian\nzhuo\nliang\njian\nchu\nhao\nlun\nshen\nbiao\nhua\npian\nyu\n"
     "die\nxu\npian\nshi\nxuan\nshi\nhun\nhua\ne\nzhong\ndi\nxie\nfu\npu\nting\njian\nqi\nyu\nzi\nzhuan\nxi\n"
     "hui\nyin\nan\nxian\nnan\nchen\nfeng\nzhu\nyang\nyan\nhuang\nxuan\nge\nnuo\nqi\nmou\nye\nwei\nxing\n"
     "teng\nzhou\nshan\njian\npo\nkui\nhuang\nhuo\nge\nying\nmi\nxiao\nmi\nxi\nqiang\nchen\nxue\nti\nsu\n"
     "bang\nchi\nqian\nshi\njiang\nyuan\nxie\nhe\ntao\nyao\nyao\nlu\nyu\nbiao\ncong\nqing\nli\nmo\nmo\nshang\n"
     "zhe\nmiu\njian\nze\njie\nlian\nlou\ncan\nou\ngun\nxi\nzhuo\nao\nao\njin\nzhe\nyi\nhu\njiang\nman\nchao\n"
     "han\nhua\nchan\nxu\nzeng\nse\nxi\nzha\ndui\nzheng\nnao\nlan\ne\nying\njue\nji\nzun\njiao\nbo\nhui\n"
     "zhuan\nwu\nzen\nzha\nshi\nqiao\ntan\nzen\npu\nsheng\nxuan\nzao\ntan\ndang\nsui\nxian\nji\njiao\njing\n"
     "zhan\nnang\nyi\nai\nzhan\npi\nhui\nhua\nyi\nyi\nshan\nrang\nnou\nqian\ndui\nta\nhu\nzhou\nhao\nai\n"
     "ying\njian\nyu\njian\nhui\ndu\nzhe\nxuan\nzan\nlei\nshen\nwei\nchan\nli\nyi\nbian\nzhe\nyan\ne\nchou\n"
     "wei\nchou\nyao\nchan\nrang\nyin\nlan\nchen\nxie\nnie\nhuan\nzan\nyi\ndang\nzhan\nyan\ndu\nyan\nji\n"
     "ding\nfu\nren\nji\njie\nhong\ntao\nrang\nshan\nqi\ntuo\nxun\nyi\nxun\nji\nren\njiang\nhui\nou\nju\nya\n"
     "ne\nxu\ne\nlun\nxiong\nsong\nfeng\nshe\nfang\njue\nzheng\ngu\nhe\nping\nzu\nshi\nxiong\nzha\nsu\nzhen\n"
     "di\nzhou\nci\nqu\nzhao\nbi\nyi\nyi\nkuang\nlei\nshi\ngua\nshi\nji\nhui\ncheng\nzhu\nshen\nhua\ndan\n"
     "gou\nquan\ngui\nxun\nyi\nzheng\ngai\nxiang\ncha\nhun\nxu\nzhou\njie\nwu\nyu\nqiao\nwu\ngao\nyou\nhui\n"
     "kuang\nshuo\nsong\nei\nqing\nzhu\nzou\nnuo\ndu\nzhuo\nfei\nke\nwei\nyu\nshei\nshen\ndiao\nchan\nliang\n"
     "zhun\nsui\ntan\nshen\nyi\nmou\nchen\ndie\nhuang\njian\nxie\nxue\nye\nwei\ne\nyu\nxuan\nchan\nzi\nan\n"
     "yan\ndi\nmi\npian\nxu\nmo\ndang\nsu\nxie\nyao\nbang\nshi\nqian\nmi\njin\nman\nzhe\njian\nmiu\ntan\nzen\n"
     "qiao\nlan\npu\njue\nyan\nqian\nzhan\nchen\ngu\nqian\nhong\nxia\nji\nhong\nhan\nhong\nxi\nxi\nhuo\nliao\n"
     "han\ndu\nlong\ndou\njiang\nqi\nshi\nli\ndeng\nwan\nbi\nshu\nxian\nfeng\nzhi\nzhi\nyan\nyan\nshi\nchu\n"
     "hui\ntun\nyi\ntun\nyi\njian\nba\nhou\ne\nchu\nxiang\nhuan\njian\nken\ngai\nju\nfu\nxi\nbin\nhao\nyu\n"
     "zhu\njia\nfen\nxi\nbo\nwen\nhuan\nbin\ndi\nzong\nfen\nyi\nzhi\nbao\nchai\nan\npi\nna\npi\ngou\nna\nyou\n"
     "diao\nmo\nsi\nxiu\nhuan\nkun\nhe\nhao\nmo\nan\nmao\nli\nni\nbi\nyu\njia\ntuan\nmao\npi\nxi\nyi\nju\nmo\n"
     "chu\ntan\nhuan\njue\nbei\nzhen\nyuan\nfu\ncai\ngong\nte\nyi\nhang\nwan\npin\nhuo\nfan\ntan\nguan\nze\n"
     "zhi\ner\nzhu\nshi\nbi\nzi\ner\ngui\npian\nbian\nmai\ndai\nsheng\nkuang\nfei\ntie\nyi\nchi\nmao\nhe\nbi\n"
     "lu\nlin\nhui\ngai\npian\nzi\njia\nxu\nzei\njiao\ngai\nzang\njian\nying\nxun\nzhen\nshe\nbin\nbin\nqiu\n"
     "she\nchuan\nzang\nzhou\nlai\nzan\nci\nchen\nshang\ntian\npei\ngeng\nxian\nmai\njian\nsui\nfu\ntan\n"
     "cong\ncong\nzhi\nji\nzhang\ndu\njin\nxiong\nchun\nyun\nbao\nzai\nlai\nfeng\ncang\nji\nsheng\nyi\nzhuan\n"
     "fu\ngou\nsai\nze\nliao\nyi\nbai\nchen\nwan\nzhi\nzhui\nbiao\nyun\nzeng\ndan\nzan\nyan\npu\nshan\nwan\n"
     "ying\njin\ngan\nxian\nzang\nbi\ndu\nshu\nyan\nshang\nxuan\nlong\ngan\nzang\nbei\nzhen\nfu\nyuan\ngong\n"
     "cai\nze\nxian\nbai\nzhang\nhuo\nzhi\nfan\ntan\npin\nbian\ngou\nzhu\nguan\ner\njian\nben\nshi\ntie\ngui\n"
     "kuang\ndai\nmao\nfei\nhe\nyi\nzei\nzhi\njia\nhui\nzi\nlin\nlu\nzang\nzi\ngai\njin\nqiu\nzhen\nlai\nshe\n"
     "fu\ndu\nji\nshu\nshang\nci\nbi\nzhou\ngeng\npei\ndan\nlai\nfeng\nzhui\nfu\nzhuan\nsai\nze\nyan\nzan\n"
     "yun\nzeng\nshan\nying\ngan\nchi\nxi\nshe\nnan\ntong\nxi\ncheng\nhe\ncheng\nzhe\nxia\ntang\nzou\nzou\n"
     "li\njiu\nfu\nzhao\ngan\nqi\nshan\nqiong\nyin\nxian\nzi\njue\nqin\nchi\nci\nchen\nchen\ndie\nju\nchao\n"
     "di\nxi\nzhan\njue\nyue\nqu\nji\nchi\nchu\ngua\nxue\nzi\ntiao\nduo\nlie\ngan\nsuo\ncu\nxi\nzhao\nsu\n"
     "yin\nju\njian\nque\ntang\nchuo\ncui\nlu\nqu\ndang\nqiu\nzi\nti\nqu\nchi\nhuang\nqiao\nqiao\njiao\nzao\n"
     "ti\ner\nzan\nzan\nzu\npa\nbao\nku\nke\ndun\njue\nfu\nchen\njian\nfang\nzhi\nta\nyue\nba\nqi\nyue\n"
     "qiang\ntuo\ntai\nyi\nnian\nling\nmei\nba\ndie\nku\ntuo\njia\nci\npao\nqia\nzhu\nju\ndian\nzhi\nfu\npan\n"
     "ju\nshan\nbo\nni\nju\nli\ngen\nyi\nji\nduo\nxian\njiao\nduo\nzhu\nquan\nkua\nzhuai\ngui\nqiong\nkui\n"
     "xiang\nchi\nlu\npian\nzhi\njia\ntiao\ncai\njian\nda\nqiao\nbi\nxian\nduo\nji\nju\nji\nshu\ntu\nchu\n"
     "jing\nnie\nxiao\nbu\nxue\ncun\nmu\nshu\nliang\nyong\njiao\nchou\nqiao\nmou\nta\njian\nqi\nwo\nwei\n"
     "chuo\njie\nji\nnie\nju\nnie\nlun\nlu\nleng\nhuai\nju\nchi\nwan\nquan\nti\nbo\nzu\nqie\nyi\ncu\nzong\n"
     "cai\nzong\npeng\nzhi\nzheng\ndian\nzhi\nyu\nduo\ndun\nchuan\nyong\nzhong\ndi\nzha\nchen\nchuai\njian\n"
     "gua\ntang\nju\nfu\nzu\ndie\npian\nrou\nnuo\nti\ncha\ntui\njian\ndao\ncuo\nqi\nta\nqiang\nnian\ndian\n"
     "ti\nji\nnie\nman\nliu\nzan\nbi\nchong\nlu\nliao\ncu\ntang\ndai\nsu\nxi\nkui\nji\nzhi\nqiang\ndi\npan\n"
     "zong\nlian\nbeng\nzao\nnian\nbie\ntui\nju\ndeng\nceng\nxian\nfan\nchu\nzhong\ndun\nbo\ncu\ncu\njue\n"
     "jue\nlin\nta\nqiao\njue\npu\nliao\ndun\ncuan\nguan\nzao\nda\nbi\nbi\nzhu\nju\nchu\nqiao\ndun\nchou\nji\n"
     "wu\nyue\nnian\nlin\nlie\nzhi\nli\nzhi\nchan\nchu\nduan\nwei\nlong\nlin\nxian\nwei\nzuan\nlan\nxie\n"
     "rang\nsa\nnie\nta\nqu\nji\ncuan\ncuo\nxi\nkui\njue\nlin\nshen\ngong\ndan\nfen\nqu\nti\nduo\nduo\ngong\n"
     "lang\nren\nluo\nai\nji\nju\ntang\nkong\nlao\nyan\nmei\nkang\nqu\nlou\nlao\nduo\nzhi\nyan\nti\ndao\n"
     "ying\nyu\nche\nya\ngui\njun\nwei\nyue\nxin\ndai\nxuan\nfan\nren\nshan\nkuang\nshu\ntun\nchen\ndai\ne\n"
     "na\nqi\nmao\nruan\nkuang\nqian\nzhuan\nhong\nhu\nqu\nkuang\ndi\nling\ndai\nao\nzhen\nfan\nkuang\nyang\n"
     "peng\nbei\ngu\ngu\npao\nzhu\nrong\ne\nba\nzhou\nzhi\nyao\nke\nyi\nzhi\nshi\nping\ner\ngong\nju\njiao\n"
     "guang\nhe\nkai\nquan\nzhou\nzai\nzhi\nshe\nliang\nyu\nshao\nyou\nwan\nyin\nzhe\nwan\nfu\nqing\nzhou\n"
     "ni\nleng\nzhe\nzhan\nliang\nzi\nhui\nwang\nchuo\nguo\nkan\nyi\npeng\nqian\ngun\nnian\nping\nguan\nbei\n"
     "lun\npai\nliang\nruan\nrou\nji\nyang\nxian\nchuan\ncou\nchun\nge\nyou\nhong\nshu\nfu\nzi\nfu\nwen\nben\n"
     "zhan\nyu\nwen\ntao\ngu\nzhen\nxia\nyuan\nlu\njiao\nchao\nzhuan\nwei\nhun\nxue\nzhe\njiao\nzhan\nbu\n"
     "lao\nfen\nfan\nlin\nge\nse\nkan\nhuan\nyi\nji\nzhui\ner\nyu\njian\nhong\nlei\npei\nli\nli\nlu\nlin\n"
     "che\nya\ngui\nxuan\ndai\nren\nzhuan\ne\nlun\nruan\nhong\ngu\nke\nlu\nzhou\nzhi\nyi\nhu\nzhen\nli\nyao\n"
     "qing\nshi\nzai\nzhi\njiao\nzhou\nquan\nlu\njiao\nzhe\nfu\nliang\nnian\nbei\nhui\ngun\nwang\nliang\n"
     "chuo\nzi\ncou\nfu\nji\nwen\nshu\npei\nyuan\nxia\nnian\nlu\nzhe\nlin\nxin\ngu\nci\nci\npi\nzui\nbian\n"
     "la\nla\nci\nxue\nban\nbian\nbian\nbian\nxue\nbian\nban\nci\nbian\nbian\nchen\nru\nnong\nnong\nchan\n"
     "chuo\nchuo\nyi\nreng\nbian\nbian\nshi\nyu\nliao\nda\nchan\ngan\nqian\nyu\nyu\nqi\nxun\nyi\nguo\nmai\n"
     "qi\nza\nwang\ntu\nzhun\nying\nda\nyun\njin\nhang\nya\nfan\nwu\nda\ne\nhai\nzhe\nda\njin\nyuan\nwei\n"
     "lian\nchi\nche\nni\ntiao\nzhi\nyi\njiong\njia\nchen\ndai\ner\ndi\npo\nzhu\ndie\nze\ntao\nshu\ntuo\nqu\n"
     "jing\nhui\ndong\nyou\nmi\nbeng\nji\nnai\nyi\njie\nzhui\nlie\nxun\ntui\nsong\nshi\ntao\npang\nhou\nni\n"
     "dun\njiong\nxuan\nxun\nbu\nyou\nxiao\nqiu\ntou\nzhu\nqiu\ndi\ndi\ntu\njing\nti\ndou\nyi\nzhe\ntong\n"
     "guang\nwu\nshi\ncheng\nsu\nzao\nqun\nfeng\nlian\nsuo\nhui\nli\ngu\nlai\nben\ncuo\njue\nbeng\nhuan\ndai\n"
     "lu\nyou\nzhou\njin\nyu\nchuo\nkui\nwei\nti\nyi\nda\nyuan\nluo\nbi\nnuo\nyu\ndang\nsui\ndun\nsui\nyan\n"
     "chuan\nchi\nti\nyu\nshi\nzhen\nyou\nyun\ne\nbian\nguo\ne\nxia\nhuang\nqiu\ndao\nda\nwei\nnan\nyi\ngou\n"
     "yao\nchou\nliu\nxun\nta\ndi\nchi\nyuan\nsu\nta\nqian\nma\nyao\nguan\nzhang\nao\nshi\nca\nchi\nsu\nzao\n"
     "zhe\ndun\ndi\nlou\nchi\ncuo\nlin\nzun\nrao\nqian\nxuan\nyu\nyi\ne\nliao\nju\nshi\nbi\nyao\nmai\nxie\n"
     "sui\nhai\nzhan\nteng\ner\nmiao\nbian\nbian\nla\nli\nyuan\nyao\nluo\nli\nyi\nting\ndeng\nqi\nyong\nshan\n"
     "han\nyu\nmang\nru\nqiong\nxi\nkuang\nfu\nkang\nbin\nfang\nxing\nna\nxin\nshen\nbang\nyuan\ncun\nhuo\n"
     "xie\nbang\nwu\nju\nyou\nhan\ntai\nqiu\nbi\npi\nbing\nshao\nbei\nwa\ndi\nzou\nye\nlin\nkuang\ngui\nzhu\n"
     "shi\nku\nyu\ngai\nhe\nqie\nzhi\nji\nhuan\nhou\nxing\njiao\nxi\ngui\nnuo\nlang\njia\nkuai\nzheng\nlang\n"
     "yun\nyan\ncheng\ndou\nxi\nlu\nfu\nwu\nfu\ngao\nhao\nlang\njia\ngeng\njun\nying\nbo\nxi\nbei\nli\nyun\n"
     "bu\nxiao\nqi\npi\nqing\nguo\nzhou\ntan\nzou\nping\nlai\nni\nchen\nyou\nbu\nxiang\ndan\nju\nyong\nqiao\n"
     "yi\ndou\nyan\nmei\nruo\nbei\ne\nshu\njuan\nyu\nyun\nhou\nkui\nxiang\nxiang\nsou\ntang\nming\nxi\nru\n"
     "chu\nzi\nzou\nye\nwu\nxiang\nyun\nhao\nyong\nbi\nmao\nchao\nfu\nliao\nyin\nzhuan\nhu\nqiao\nyan\nzhang\n"
     "man\nqiao\nxu\ndeng\nbi\nxun\nbi\nzeng\nwei\nzheng\nmao\nshan\nlin\npo\ndan\nmeng\nye\ncao\nkuai\nfeng\n"
     "meng\nzou\nkuang\nlian\nzan\nchan\nyou\nji\nyan\nchan\ncuo\nling\nhuan\nxi\nfeng\nzan\nli\nyou\nding\n"
     "qiu\nzhuo\npei\nzhou\nyi\ngan\nyu\njiu\nyan\nzui\nmao\nzhen\nxu\ndou\nzhen\nfen\nyuan\nfu\nyun\ntai\n"
     "tian\nqia\ntuo\ncu\nhan\ngu\nsu\npo\nchou\nzai\nming\nlao\nchuo\nchou\nyou\ntong\nzhi\nxian\njiang\n"
     "cheng\nyin\ntu\njiao\nmei\nku\nsuan\nlei\npu\nzui\nhai\nyan\nshai\nniang\nwei\nlu\nlan\nyan\ntao\npei\n"
     "zhan\nchun\ntan\nzui\nzhui\ncu\nkun\nti\nxian\ndu\nhu\nxu\nxing\ntan\nqiu\nchun\nyun\npo\nke\nsou\nmi\n"
     "quan\nchou\ncuo\nyun\nyong\nang\nzha\nhai\ntang\njiang\npiao\nchen\nyu\nli\nzao\nlao\nyi\njiang\nbu\n"
     "jiao\nxi\ntan\nfa\nnong\nyi\nli\nju\nyan\nyi\nniang\nru\nxun\nchou\nyan\nling\nmi\nmi\nniang\nxin\n"
     "jiao\nshai\nmi\nyan\nbian\ncai\nshi\nyou\nshi\nshi\nli\nzhong\nye\nliang\nxi\njin\njin\nqiu\nyi\nliao\n"
     "dao\nzhao\nding\npo\nqiu\nba\nfu\nzhen\nzhi\nba\nluan\nfu\nnai\ndiao\nshan\nqiao\nkou\nchuan\nzi\nfan\n"
     "hua\nhua\nhan\ngang\nqi\nmang\nri\ndi\nsi\nxi\nyi\nchai\nshi\ntu\nxi\nnu\nqian\nqiu\njian\npi\nye\njin\n"
     "ba\nfang\nchen\nxing\ndou\nyue\nqian\nfu\npi\nna\nxin\ne\njue\ndun\ngou\nyin\nqian\nban\nsa\nren\nchao\n"
     "niu\nfen\nyun\nyi\nqin\npi\nguo\nhong\nyin\njun\ndiao\nyi\nzhong\nxi\ngai\nri\nhuo\ntai\nkang\nyuan\n"
     "lu\ne\nqin\nduo\nzi\nni\ntu\nshi\nmin\ngu\nke\nling\nbing\nsi\ngu\nbo\npi\nyu\nsi\nzuo\nbu\nyou\ntian\n"
     "jia\nzhen\nshi\nshi\nzhi\nju\nchan\nshi\nshi\nxuan\nzhao\nbao\nhe\nbi\nsheng\nchu\nshi\nbo\nzhu\nchi\n"
     "za\npo\ntong\nqian\nfu\nzhai\nliu\nqian\nfu\nli\nyue\npi\nyang\nban\nbo\njie\ngou\nshu\nzheng\nmu\nxi\n"
     "xi\ndi\njia\nmu\ntan\nhuan\nyi\nsi\nkuang\nka\nbei\njian\ntong\nxing\nhong\njiao\nchi\ner\nluo\nbing\n"
     "shi\nmou\njia\nyin\njun\nzhou\nchong\nxiang\ntong\nmo\nlei\nji\nyu\nxu\nren\nzun\nzhi\nqiong\nshan\n"
     "chi\nxian\nxing\nquan\npi\ntie\nzhu\nxiang\nming\nkua\nyao\nxian\nxian\nxiu\njun\ncha\nlao\nji\npi\nru\n"
     "mi\nyi\nyin\nguang\nan\ndiu\nyou\nse\nkao\nqian\nluan\nsi\nai\ndiao\nhan\nrui\nshi\nkeng\nqiu\nxiao\n"
     "zhe\nxiu\nzang\nti\ncuo\ngua\nhong\nzhong\ntou\nlu\nmei\nlang\nwan\nxin\nyun\nbei\nwu\nsu\nyu\nchan\n"
     "ding\nbo\nhan\njia\nhong\ncuan\nfeng\nchan\nwan\nzhi\nsi\nxuan\nhua\nyu\ntiao\nkuang\nzhuo\nlue\nxing\n"
     "qin\nshen\nhan\nlue\nye\nchu\nzeng\nju\nxian\ntie\nmang\npu\nli\npan\nrui\ncheng\ngao\nli\nte\nbing\n"
     "zhu\nzhen\ntu\nliu\nzui\nju\nchang\nyuan\njian\ngang\ndiao\ntao\nchang\nlun\nguo\nling\npi\nlu\nli\n"
     "qiang\npou\njuan\nmin\nzui\npeng\nan\npi\nxian\nya\nzhui\nlei\nke\nkong\nta\nkun\ndu\nnei\nchui\nzi\n"
     "zheng\nben\nnie\nzong\nchun\ntan\nding\nqi\nqian\nzhui\nji\nyu\njin\nguan\nmao\nchang\ntian\nxi\nlian\n"
     "tao\ngu\ncuo\nshu\nzhen\nlu\nmeng\nlu\nhua\nbiao\nga\nlai\nken\nfang\nwu\nnai\nwan\nzan\nhu\nde\nxian\n"
     "pian\nhuo\nliang\nfa\nmen\nkai\nying\ndi\nlian\nguo\nxian\ndu\ntu\nwei\nzong\nfu\nrou\nji\ne\njun\n"
     "chen\nti\nzha\nhu\nyang\nduan\nxia\nyu\nkeng\nsheng\nhuang\nwei\nfu\nzhao\ncha\nqie\nshi\nhong\nkui\n"
     "tian\nmou\nqiao\nqiao\nhou\ntou\ncong\nhuan\nye\nmin\njian\nduan\njian\nsong\nkui\nhu\nxuan\nduo\njie\n"
     "zhen\nbian\nzhong\nzi\nxiu\nye\nmei\npai\nai\njie\nqian\nmei\nsuo\nda\nbang\nxia\nlian\nsuo\nkai\nliu\n"
     "yao\nye\nnou\nweng\nrong\ntang\nsuo\nqiang\nli\nshuo\nchui\nbo\npan\nda\nbi\nsang\ngang\nzi\nwu\nying\n"
     "huang\ntiao\nliu\nkai\nsun\nsha\nsou\nwan\nhao\nzhen\nzhen\nlang\nyi\nyuan\ntang\nnie\nxi\njia\nge\nma\n"
     "juan\nsong\nzu\nsuo\nxia\nfeng\nwen\nna\nlu\nsuo\nou\nzu\ntuan\nxiu\nguan\nxuan\nlian\nshou\nao\nman\n"
     "mo\nluo\nbi\nwei\nliu\ndi\nsan\nzong\nyi\nlu\nao\nkeng\nqiang\ncui\nqi\nchang\ntang\nman\nyong\nchan\n"
     "feng\njing\nbiao\nshu\nlou\nxiu\ncong\nlong\nzan\njian\ncao\nli\nxia\nxi\nkang\nshuang\nbeng\nzhang\n"
     "qian\ncheng\nlu\nhua\nji\npu\nhui\nqiang\npo\nlin\nse\nxiu\nsan\ncheng\nkui\nsi\nliu\nnao\nhuang\npie\n"
     "sui\nfan\nqiao\nquan\nyang\ntang\nxiang\njue\njiao\nzun\nliao\nqie\nlao\ndui\nxin\nzan\nji\njian\n"
     "zhong\ndeng\nya\nying\ndui\njue\nnou\nzan\npu\ntie\nfan\ncheng\nding\nshan\nkai\njian\nfei\nsui\nlu\n"
     "juan\nhui\nyu\nlian\nzhuo\nqiao\njian\nzhuo\nlei\nbi\ntie\nhuan\nye\nduo\nguo\ndang\nju\nfen\nda\nbei\n"
     "yi\nai\nzong\nxun\ndiao\nzhu\nheng\nzhui\nji\nnie\nhe\nhuo\nqing\nbin\nying\nkui\nning\nxu\njian\njian\n"
     "qian\ncha\nzhi\nmie\nli\nlei\nji\nzuan\nkuang\nshang\npeng\nla\ndu\nshuo\nchuo\nlu\nbiao\nbao\nlu\n"
     "xian\nkuan\nlong\ne\nlu\nxin\njian\nlan\nbo\njian\nyao\nchan\nxiang\njian\nxi\nguan\ncang\nnie\nlei\n"
     "cuan\nqu\npan\nluo\nzuan\nluan\nzao\nnie\njue\ntang\nzhu\nlan\njin\nga\nyi\nzhen\nding\nzhao\npo\nliao\n"
     "tu\nqian\nchuan\nshan\nsa\nfan\ndiao\nmen\nnu\nyang\nchai\nxing\ngai\nbu\ntai\nju\ndun\nchao\nzhong\n"
     "na\nbei\ngang\nban\nqian\nyao\nqin\njun\nwu\ngou\nkang\nfang\nhuo\ntou\nniu\nba\nyu\nqian\nzheng\nqian\n"
     "gu\nbo\nke\npo\nbu\nbo\nyue\nzuan\nmu\ntan\njia\ndian\nyou\ntie\nbo\nling\nshuo\nqian\nmao\nbao\nshi\n"
     "xuan\nta\nbi\nni\npi\nduo\nxing\nkao\nlao\ner\nmang\nya\nyou\ncheng\njia\nye\nnao\nzhi\ndang\ntong\nlu\n"
     "diao\nyin\nkai\nzha\nzhu\nxi\nding\ndiu\nxian\nhua\nquan\nsha\nha\ndiao\nge\nming\nzheng\nse\njiao\nyi\n"
     "chan\nchong\ntang\nan\nyin\nru\nzhu\nlao\npu\nwu\nlai\nte\nlian\nkeng\nxiao\nsuo\nli\nzeng\nchu\nguo\n"
     "gao\ne\nxiu\ncuo\nlue\nfeng\nxin\nliu\nkai\njian\nrui\nti\nlang\nqin\nju\na\nqiang\nzhe\nnuo\ncuo\nmao\n"
     "ben\nqi\nde\nke\nkun\nchang\nxi\ngu\nluo\nchui\nzhui\njin\nzhi\nxian\njuan\nhuo\npei\ntan\nding\njian\n"
     "ju\nmeng\nzi\nqie\nying\nkai\nqiang\nsi\ne\ncha\nqiao\nzhong\nduan\nsou\nhuang\nhuan\nai\ndu\nmei\nlou\n"
     "zi\nfei\nmei\nmo\nzhen\nbo\nge\nnie\ntang\njuan\nnie\nna\nliu\ngao\nbang\nyi\njia\nbin\nrong\nbiao\n"
     "tang\nman\nluo\nbeng\nyong\njing\ndi\nzu\nxuan\nliu\nchan\njue\nliao\npu\nlu\ndui\nlan\npu\ncuan\n"
     "qiang\ndeng\nhuo\nlei\nhuan\nzhuo\nlian\nyi\ncha\nbiao\nla\nchan\nxiang\nzhang\nchang\njiu\nao\ndie\n"
     "qu\nliao\nmi\nzhang\nmen\nma\nshuan\nshan\nhuo\nmen\nyan\nbi\nhan\nbi\nshan\nkai\nkang\nbeng\nhong\n"
     "run\nsan\nxian\nxian\njian\nmin\nxia\nshui\ndou\nzha\nnao\nzhan\npeng\nxia\nling\nbian\nbi\nrun\nai\n"
     "guan\nge\nge\nfa\nchu\nhong\ngui\nmin\nse\nkun\nlang\nlu\nting\nsha\nju\nyue\nyue\nchan\nqu\nlin\n"
     "chang\nshai\nkun\nyan\nwen\nyan\ne\nhun\nyu\nwen\nhong\nbao\nhong\nqu\nyao\nwen\nban\nan\nwei\nyin\n"
     "kuo\nque\nlan\ndu\nquan\nfeng\ntian\nnie\nta\nkai\nhe\nque\nchuang\nguan\ndou\nqi\nkui\ntang\nguan\n"
     "piao\nkan\nxi\nhui\nchan\npi\ndang\nhuan\nta\nwen\nta\nmen\nshuan\nshan\nyan\nhan\nbi\nwen\nchuang\n"
     "run\nwei\nxian\nhong\njian\nmin\nkang\nmen\nzha\nnao\ngui\nwen\nta\nmin\nlu\nkai\nfa\nge\nhe\nkun\njiu\n"
     "yue\nlang\ndu\nyu\nyan\nchang\nxi\nwen\nhun\nyan\ne\nchan\nlan\nqu\nhui\nkuo\nque\nhe\ntian\nda\nque\n"
     "han\nhuan\nfu\nfu\nle\ndui\nxin\nqian\nwu\ngai\nzhi\nyin\nyang\ndou\ne\nsheng\nban\npei\nkeng\nyun\n"
     "ruan\nzhi\npi\njing\nfang\nyang\nyin\nzhen\njie\ncheng\ne\nqu\ndi\nzu\nzuo\ndian\nling\na\ntuo\ntuo\n"
     "bei\nbing\nfu\nji\nlu\nlong\nchen\nxing\nduo\nlou\nmo\njiang\nshu\nduo\nxian\ner\ngui\nyu\ngai\nshan\n"
     "jun\nqiao\nxing\nchun\nfu\nbi\nxia\nshan\nsheng\nzhi\npu\ndou\nyuan\nzhen\nchu\nxian\ndao\nnie\nyun\n"
     "xian\npei\nfei\nzou\nyi\ndui\nlun\nyin\nju\nchui\nchen\npi\nling\ntao\nxian\nlu\nsheng\nxian\nyin\nzhu\n"
     "yang\nreng\nxia\nchong\nyan\nyin\nshu\ndi\nyu\nlong\nwei\nwei\nnie\ndui\nsui\nan\nhuang\njie\nsui\nyin\n"
     "gai\nyan\nhui\nge\nyun\nwu\nkui\nai\nxi\ntang\nji\nzhang\ndao\nao\nxi\nyin\nsa\nrao\nlin\ntui\ndeng\n"
     "jiao\nsui\nsui\nao\nxian\nfen\nni\ner\nji\ndao\nxi\nyin\nzhi\nhui\nlong\nxi\nli\nli\nli\nzhui\nhu\nzhi\n"
     "sun\njuan\nnan\nyi\nque\nyan\nqin\nqian\nxiong\nya\nji\ngu\nhuan\nzhi\ngou\njuan\nci\nyong\nju\nchu\n"
     "hu\nza\nluo\nyu\nchou\ndiao\nsui\nhan\nwo\nshuang\nguan\nchu\nza\nyong\nji\nxi\nchou\nliu\nli\nnan\n"
     "xue\nza\nji\nji\nyu\nyu\nxue\nna\nfou\nse\nmu\nwen\nfen\npang\nyun\nli\nchi\nyang\nling\nlei\nan\nbao\n"
     "wu\ndian\ndang\nhu\nwu\ndiao\nxu\nji\nmu\nchen\nxiao\nzha\nting\nzhen\npei\nmei\nling\nqi\nzhou\nhuo\n"
     "sha\nfei\nhong\nzhan\nyin\nni\nzhu\ntun\nlin\nling\ndong\nying\nwu\nling\nshuang\nling\nxia\nhong\nyin\n"
     "mai\nmai\nyun\nliu\nmeng\nbin\nwu\nwei\nkuo\nyin\nxi\nyi\nai\ndan\nteng\nxian\nyu\nlu\nlong\ndai\nji\n"
     "pang\nyang\nba\npi\nwei\nfeng\nxi\nji\nmai\nmeng\nmeng\nlei\nli\nhuo\nai\nfei\ndai\nlong\nling\nai\n"
     "feng\nli\nbao\nhe\nhe\nhe\nbing\nqing\nqing\njing\ntian\nzhen\njing\ncheng\nqing\njing\njing\ndian\n"
     "jing\ntian\nfei\nfei\nkao\nmi\nmian\nmian\nbao\nye\ntian\nhui\nye\nge\nding\ncha\nqian\nren\ndi\ndu\n"
     "wu\nren\nqin\njin\nxue\nniu\nba\nyin\nsa\nna\nmo\nzu\nda\nban\nyi\nyao\ntao\nbei\njie\nhong\npao\nyang\n"
     "bing\nyin\nge\ntao\njie\nxie\nan\nan\nhen\ngong\nqia\nda\nqiao\nting\nman\nying\nsui\ntiao\nqiao\nxuan\n"
     "kong\nbeng\nta\nshang\nbing\nkuo\nju\nla\nxie\nrou\nbang\neng\nqiu\nqiu\nhe\nqiao\nmu\nju\njian\nbian\n"
     "di\njian\nwen\ntao\ngou\nta\nbei\nxie\npan\nge\nbi\nkuo\ntang\nlou\ngui\nqiao\nxue\nji\njian\njiang\n"
     "chan\nda\nhu\nxian\nqian\ndu\nwa\njian\nlan\nwei\nren\nfu\nmei\nquan\nge\nwei\nqiao\nhan\nchang\nkuo\n"
     "rou\nyun\nshe\nwei\nge\nbai\ntao\ngou\nyun\ngao\nbi\nwei\nsui\ndu\nwa\ndu\nwei\nren\nfu\nhan\nwei\nyun\n"
     "tao\njiu\njiu\nxian\nxie\nxian\nji\nyin\nza\nyun\nshao\nle\npeng\nhuang\nying\nyun\npeng\nan\nyin\n"
     "xiang\nhu\nye\nding\nqing\nkui\nxiang\nshun\nhan\nxu\nyi\nxu\ne\nsong\nkui\nqi\nhang\nyu\nwan\nban\n"
     "dun\ndi\ndan\npan\npo\nling\nche\njing\nlei\nhe\nqiao\ne\ne\nwei\nxie\nkuo\nshen\nyi\nyi\nhai\ndui\nyu\n"
     "ping\nlei\nfu\njia\ntou\nhui\nkui\njia\nluo\nting\ncheng\nying\nyun\nhu\nhan\njing\ntui\ntui\npin\nlai\n"
     "tui\nzi\nzi\nchui\nding\nlai\ntan\nhan\nqian\nke\ncui\nxuan\nqin\nyi\nsai\nti\ne\ne\nyan\nwen\nkan\n"
     "yong\nzhuan\nyan\nxian\nxin\nyi\nyuan\nsang\ndian\ndian\njiang\nkui\nlei\nlao\npiao\nwai\nman\ncu\nyao\n"
     "hao\nqiao\ngu\nxun\nyan\nhui\nchan\nru\nmeng\nbin\nxian\npin\nlu\nlan\nnie\nquan\nye\nding\nqing\nhan\n"
     "xiang\nshun\nxu\nxu\nwan\ngu\ndun\nqi\nban\nsong\nhang\nyu\nlu\nling\npo\njing\njie\njia\nting\nhe\n"
     "ying\njiong\nke\nyi\npin\nhui\ntui\nhan\nying\nying\nke\nti\nyong\ne\nzhuan\nyan\ne\nnie\nman\ndian\n"
     "sang\nhao\nlei\nchan\nru\npin\nquan\nfeng\nbiao\ngua\nfu\nxia\nzhan\nbiao\nsa\nba\ntai\nlie\ngua\nxuan\n"
     "shao\nju\nbiao\nsi\nwei\nyang\nyao\nsou\nkai\nsou\nfan\nliu\nxi\nliu\npiao\npiao\nliu\nbiao\nbiao\n"
     "biao\nliao\nbiao\nse\nfeng\nxiu\nfeng\nyang\nzhan\nbiao\nsa\nju\nsi\nsou\nyao\nliu\npiao\nbiao\nbiao\n"
     "fei\nfan\nfei\nfei\nshi\nshi\ncan\nji\nding\nsi\ntuo\nzhan\nsun\nxiang\ntun\nren\nyu\njuan\nchi\nyin\n"
     "fan\nfan\nsun\nyin\ntou\nyi\nzuo\nbi\njie\ntao\nbao\nci\ntie\nsi\nbao\nshi\nduo\nhai\nren\ntian\njiao\n"
     "jia\nbing\nyao\ntong\nci\nxiang\nyang\njuan\ner\nyan\nle\nxi\ncan\nbo\nnei\ne\nbu\njun\ndou\nsu\nyu\n"
     "shi\nyao\nhun\nguo\nshi\njian\nzhui\nbing\nxian\nbu\nye\ntan\nfei\nzhang\nwei\nguan\ne\nnuan\nyun\nhu\n"
     "huang\ntie\nhui\njian\nhou\nai\ntang\nfen\nwei\ngu\ncha\nsong\ntang\nbo\ngao\nxi\nkui\nliu\nsou\ntao\n"
     "ye\nwen\nmo\ntang\nman\nbi\nyu\nxiu\njin\nsan\nkui\nzhuan\nshan\nchi\ndan\nyi\nji\nrao\ncheng\nyong\n"
     "tao\nwei\nxiang\nzhan\nfen\nhai\nmeng\nyan\nmo\nchan\nxiang\nluo\nzan\nnang\nshi\nding\nji\ntuo\ntang\n"
     "tun\nxi\nren\nyu\nchi\nfan\nyin\njian\nshi\nbao\nsi\nduo\nyi\ner\nrao\nxiang\nhe\nle\njiao\nxi\nbing\n"
     "bo\ndou\ne\nyu\nnei\njun\nguo\nhun\nxian\nguan\ncha\nkui\ngu\nsou\nchan\nye\nmo\nbo\nliu\nxiu\njin\n"
     "man\nsan\nzhuan\nnang\nshou\nkui\nguo\nxiang\nfen\nbo\nni\nbi\nbo\ntu\nhan\nfei\njian\nan\nai\nfu\n"
     "xian\nyun\nxin\nfen\npin\nxin\nma\nyu\nfeng\nhan\ndi\ntuo\nzhe\nchi\nxun\nzhu\nzhi\npei\nxin\nri\nsa\n"
     "yun\nwen\nzhi\ndan\nlu\nyou\nbo\nbao\njue\ntuo\nyi\nqu\nwen\nqu\njiong\npo\nzhao\nyuan\npei\nzhou\nju\n"
     "zhu\nnu\nju\npi\nzang\njia\nling\nzhen\ntai\nfu\nyang\nshi\nbi\ntuo\ntuo\nsi\nliu\nma\npian\ntao\nzhi\n"
     "rong\nteng\ndong\nxun\nquan\nshen\njiong\ner\nhai\nbo\nzhu\nyin\nluo\nzhou\ndan\nhai\nliu\nju\nsong\n"
     "qin\nmang\nlang\nhan\ntu\nxuan\ntui\njun\ne\ncheng\nxing\nai\nlu\nzhui\nzhou\nshe\npian\nkun\ntao\nlai\n"
     "zong\nke\nqi\nqi\nyan\nfei\nsao\nyan\nge\nyao\nwu\npian\ncong\npian\nqian\nfei\nhuang\nqian\nhuo\nyu\n"
     "ti\nquan\nxia\nzong\nkui\nrou\nsi\ngua\ntuo\ngui\nsou\nqian\ncheng\nzhi\nliu\npeng\nteng\nxi\ncao\ndu\n"
     "yan\nyuan\nzou\nsao\nshan\nqi\nzhi\nshuang\nlu\nxi\nluo\nzhang\nmo\nao\ncan\nbiao\ncong\nqu\nbi\nzhi\n"
     "yu\nxu\nhua\nbo\nsu\nxiao\nlin\nzhan\ndun\nliu\ntuo\nceng\ndian\njiao\ntie\nyan\nluo\nzhan\njing\nyi\n"
     "ye\ntuo\npin\nzhou\nyan\nlong\nlu\nteng\nxiang\nji\nshuang\nju\nxi\nhuan\nli\nbiao\nma\nyu\ntuo\nxun\n"
     "chi\nqu\nri\nbo\nlu\nzang\nshi\nsi\nfu\nju\nzou\nzhu\ntuo\nnu\njia\nyi\ndai\nxiao\nma\nyin\njiao\nhua\n"
     "luo\nhai\npian\nbiao\nli\ncheng\nyan\nxing\nqin\njun\nqi\nqi\nke\nzhui\nzong\nsu\ncan\npian\nzhi\nkui\n"
     "sao\nwu\nao\nliu\nqian\nshan\nbiao\nluo\ncong\nchan\nzhou\nji\nshuang\nxiang\ngu\nwei\nwei\nwei\nyu\n"
     "gan\nyi\nang\ntou\njie\nbao\nbei\nci\nti\ndi\nku\nhai\nqiao\nhou\nkua\nge\ntui\ngeng\npian\nbi\nke\n"
     "qia\nyu\nsui\nlou\nbo\nxiao\nbang\nbo\nci\nkuan\nbin\nmo\nliao\nlou\nxiao\ndu\nzang\nsui\nti\nbin\n"
     "kuan\nlu\ngao\ngao\nqiao\nkao\nqiao\nlao\nsao\nbiao\nkun\nkun\ndi\nfang\nxiu\nran\nmao\ndan\nkun\nbin\n"
     "fa\ntiao\npi\nzi\nfa\nran\nti\nbao\nbi\nmao\nfu\ner\nrong\nqu\ngong\nxiu\nkuo\nji\npeng\nzhua\nshao\n"
     "suo\nti\nli\nbin\nzong\ndi\npeng\nsong\nzheng\nquan\nzong\nshun\njian\ntuo\nhu\nla\njiu\nqi\nlian\n"
     "zhen\nbin\npeng\nma\nsan\nman\nman\nseng\nxu\nlie\nqian\nqian\nnang\nhuan\nkuo\nning\nbin\nlie\nrang\n"
     "dou\ndou\nnao\nhong\nxi\ndou\nhan\ndou\ndou\njiu\nchang\nyu\nyu\nge\nyan\nfu\nqin\ngui\nzong\nliu\ngui\n"
     "shang\nyu\ngui\nmei\nji\nqi\nga\nkui\nhun\nba\npo\nmei\nxu\nyan\nxiao\nliang\nyu\ntui\nqi\nwang\nliang\n"
     "wei\ngan\nchi\npiao\nbi\nmo\nji\nxu\nchou\nyan\nzhan\nyu\ndao\nren\njie\nba\nhong\ntuo\ndiao\nji\nxu\n"
     "e\ne\nsha\nhang\ntun\nmo\njie\nshen\nban\nyuan\npi\nlu\nwen\nhu\nlu\nza\nfang\nfen\nna\nyou\npian\nmo\n"
     "he\nxia\nqu\nhan\npi\nling\ntuo\nbo\nqiu\nping\nfu\nbi\nci\nwei\nju\ndiao\nba\nyou\ngun\npi\nnian\n"
     "xing\ntai\nbao\nfu\nzha\nju\ngu\nshi\ndong\ndai\nta\njie\nshu\nhou\nxiang\ner\nan\nwei\nzhao\nzhu\nyin\n"
     "lie\nluo\ntong\nti\nyi\nbing\nwei\njiao\nku\ngui\nxian\nge\nhui\nlao\nfu\nkao\nxiu\nduo\njun\nti\nmian\n"
     "shao\nzha\nsuo\nqin\nyu\nnei\nzhe\ngun\ngeng\nsu\nwu\nqiu\nshan\npu\nhuan\ntiao\nli\nsha\nsha\nkao\n"
     "meng\ncheng\nli\nzou\nxi\nyong\nshen\nzi\nqi\nzheng\nxiang\nnei\nchun\nji\ndiao\nqie\ngu\nzhou\ndong\n"
     "lai\nfei\nni\nyi\nkun\nlu\njiu\nchang\njing\nlun\nling\nzou\nli\nmeng\nzong\nzhi\nnian\nhu\nyu\ndi\n"
     "shi\nshen\nhuan\nti\nhou\nxing\nzhu\nla\nzong\nzei\nbian\nbian\nhuan\nquan\nzei\nwei\nwei\nyu\nchun\n"
     "rou\ndie\nhuang\nlian\nyan\nqiu\nqiu\njian\nbi\ne\nyang\nfu\nsai\ngan\nxia\ntuo\nhu\nshi\nruo\nxuan\n"
     "wen\nqian\nhao\nwu\nfang\nsao\nliu\nma\nshi\nshi\nguan\nzi\nteng\nta\nyao\ne\nyong\nqian\nqi\nwen\nruo\n"
     "shen\nlian\nao\nle\nhui\nmin\nji\ntiao\nqu\njian\nshen\nman\nxi\nqiu\nbiao\nji\nji\nzhu\njiang\nxiu\n"
     "zhuan\nyong\nzhang\nkang\nxue\nbie\nyu\nqu\nxiang\nbo\njiao\nxun\nsu\nhuang\nzun\nshan\nshan\nfan\ngui\n"
     "lin\nxun\nmiao\nxi\nzeng\nxiang\nfen\nguan\nhou\nkuai\nzei\nsao\nzhan\ngan\ngui\nying\nli\nchang\nlei\n"
     "shu\nai\nru\nji\nxu\nhu\nshu\nli\nlie\nli\nmie\nzhen\nxiang\ne\nlu\nguan\nli\nxian\nyu\ndao\nji\nyou\n"
     "tun\nlu\nfang\nba\nhe\nba\nping\nnian\nlu\nyou\nzha\nfu\nba\nbao\nhou\npi\ntai\ngui\njie\nkao\nwei\ner\n"
     "tong\nzei\nhou\nkuai\nji\njiao\nxian\nzha\nxiang\nxun\ngeng\nli\nlian\njian\nli\nshi\ntiao\ngun\nsha\n"
     "huan\njun\nji\nyong\nqing\nling\nqi\nzou\nfei\nkun\nchang\ngu\nni\nnian\ndiao\njing\nshen\nshi\nzi\n"
     "fen\ndie\nbi\nchang\nti\nwen\nwei\nsai\ne\nqiu\nfu\nhuang\nquan\njiang\nbian\nsao\nao\nqi\nta\nguan\n"
     "yao\npang\njian\nle\nbiao\nxue\nbie\nman\nmin\nyong\nwei\nxi\ngui\nshan\nlin\nzun\nhu\ngan\nli\nzhan\n"
     "guan\nniao\nyi\nfu\nli\njiu\nbu\nyan\nfu\ndiao\nji\nfeng\nru\ngan\nshi\nfeng\nming\nbao\nyuan\nzhi\nhu\n"
     "qin\nfu\nban\nwen\njian\nshi\nyu\nfou\nyao\njue\njue\npi\nhuan\nzhen\nbao\nyan\nya\nzheng\nfang\nfeng\n"
     "wen\nou\ndai\nge\nru\nling\nmie\nfu\ntuo\nmin\nli\nbian\nzhi\nge\nyuan\nci\nqu\nxiao\nchi\ndan\nju\n"
     "yao\ngu\nzhong\nyu\nyang\nyu\nya\ntie\nyu\ntian\nying\ndui\nwu\ner\ngua\nai\nzhi\nyan\nheng\nxiao\njia\n"
     "lie\nzhu\nyang\nti\nhong\nluo\nru\nmou\nge\nren\njiao\nxiu\nzhou\nchi\nluo\nheng\nnian\ne\nluan\njia\n"
     "ji\ntu\nhuan\ntuo\nbu\nwu\njuan\nyu\nbo\njun\njun\nbi\nxi\njun\nju\ntu\njing\nti\ne\ne\nkuang\nhu\nwu\n"
     "shen\nlai\njiao\npan\nlu\npi\nshu\nfu\nan\nzhuo\npeng\nqin\nqian\nbei\ndiao\nlu\nque\njian\nju\ntu\nya\n"
     "yuan\nqi\nli\nye\nzhui\nkong\nduo\nkun\nsheng\nqi\njing\nyi\nyi\njing\nzi\nlai\ndong\nqi\nchun\ngeng\n"
     "ju\njue\nyi\nzun\nji\nshu\nying\nchi\nmiao\nrou\nan\nqiu\nti\nhu\nti\ne\njie\nmao\nfu\nchun\ntu\nyan\n"
     "he\nyuan\npian\nkun\nmei\nhu\nying\nchuan\nwu\nju\ndong\ncang\nfang\nhe\nying\nyuan\nxian\nweng\nshi\n"
     "he\nchu\ntang\nxia\nruo\nliu\nji\ngu\njian\nsun\nhan\nci\nci\nyi\nyao\nyan\nji\nli\ntian\nkou\nti\nti\n"
     "yi\ntu\nma\nxiao\ngao\ntian\nchen\nji\ntuan\nzhe\nao\nyao\nyi\nou\nchi\nzhi\nliu\nyong\nlu\nbi\nshuang\n"
     "zhuo\nyu\nwu\njue\nyin\nti\nsi\njiao\nyi\nhua\nbi\nying\nsu\nhuang\nfan\njiao\nliao\nyan\ngao\njiu\n"
     "xian\nxian\ntu\nmai\nzun\nyu\nying\nlu\ntuan\nxian\nxue\nyi\npi\nshu\nluo\nxi\nyi\nji\nze\nyu\nzhan\n"
     "ye\nyang\npi\nning\nhu\nmi\nying\nmeng\ndi\nyue\nyu\nlei\nbu\nlu\nhe\nlong\nshuang\nyue\nying\nguan\n"
     "qu\nli\nluan\nniao\njiu\nji\nyuan\nming\nshi\nou\nya\ncang\nbao\nzhen\ngu\ndong\nlu\nya\nxiao\nyang\n"
     "ling\nchi\nqu\nyuan\nxue\ntuo\nsi\nzhi\ner\ngua\nxiu\nheng\nzhou\nge\nluan\nhong\nwu\nbo\nli\njuan\ngu\n"
     "e\nyu\nxian\nti\nwu\nque\nmiao\nan\nkun\nbei\npeng\nqian\nchun\ngeng\nyuan\nsu\nhu\nhe\ne\ngu\nqiu\nci\n"
     "mei\nwu\nyi\nyao\nweng\nliu\nji\nyi\njian\nhe\nyi\nying\nzhe\nliu\nliao\njiao\njiu\nyu\nlu\nhuan\nzhan\n"
     "ying\nhu\nmeng\nguan\nshuang\nlu\njin\nling\njian\nxian\ncuo\njian\njian\nyan\ncuo\nlu\nyou\ncu\nji\n"
     "pao\ncu\npao\nzhu\njun\nzhu\njian\nmi\nmi\nyu\nliu\nchen\njun\nlin\nni\nqi\nlu\njiu\njun\njing\nli\n"
     "xiang\nxian\njia\nmi\nli\nshe\nzhang\nlin\njing\nqi\nling\nyan\ncu\nmai\nmai\nhe\nchao\nfu\nmian\nmian\n"
     "fu\npao\nqu\nqu\nmou\nfu\nxian\nlai\nqu\nmian\nchi\nfeng\nfu\nqu\nmian\nma\nme\nmo\nhui\nmo\nzou\nnun\n"
     "fen\nhuang\nhuang\njin\nguang\ntian\ntou\nhong\nhua\nkuang\nhong\nshu\nli\nnian\nchi\nhei\nhei\nyi\n"
     "qian\ndan\nxi\ntun\nmo\nmo\nqian\ndai\nchu\nyou\ndian\nyi\nxia\nyan\nqu\nmei\nyan\nqing\nyue\nli\ndang\n"
     "du\ncan\nyan\nyan\nyan\ndan\nan\nzhen\ndai\ncan\nyi\nmei\nzhan\nyan\ndu\nlu\nzhi\nfen\nfu\nfu\nmian\n"
     "mian\nyuan\ncu\nqu\nchao\nwa\nzhu\nzhi\nmeng\nao\nbie\ntuo\nbi\nyuan\nchao\ntuo\nding\nmi\nnai\nding\n"
     "zi\ngu\ngu\ndong\nfen\ntao\nyuan\npi\nchang\ngao\nqi\nyuan\ntang\nteng\nshu\nshu\nfen\nfei\nwen\nba\n"
     "diao\ntuo\nzhong\nqu\nsheng\nshi\nyou\nshi\nting\nwu\nju\njing\nhun\nju\nyan\ntu\nsi\nxi\nxian\nyan\n"
     "lei\nbi\nyao\nqiu\nhan\nwu\nwu\nhou\nxie\ne\nzha\nxiu\nweng\nzha\nnong\nnang\nqi\nzhai\nji\nzi\nji\nji\n"
     "qi\nji\nchi\nchen\nchen\nhe\nya\nyin\nxie\nbao\nze\nxie\nchai\nchi\nyan\nju\ntiao\nling\nling\nchu\n"
     "quan\nxie\nken\nnie\njiu\nyao\nchuo\nyun\nyu\nchu\nyi\nni\nze\nzou\nqu\nyun\nyan\nou\ne\nwo\nyi\nci\n"
     "zou\ndian\nchu\njin\nya\nchi\nchen\nhe\nyin\nju\nling\nbao\ntiao\nzi\nken\nyu\nchuo\nqu\nwo\nlong\n"
     "pang\ngong\npang\nyan\nlong\nlong\ngong\nkan\nda\nling\nda\nlong\ngong\nkan\ngui\nqiu\nbie\ngui\nyue\n"
     "chui\nhe\njue\nxie\nyu\n"},
    {0x9FC3, "shan\n"},
    {0x9FCD, "gang\nta\nmai\n"},
    {0x9FD4, "ge\ndan\n"},
    {0x9FEB, "ao\ntian\nni\n"},
    {0x9FF4, "dong\nzhi\nlang\nan\n"},
    {0x9FFA, "mai\n"},
    {0xA730, "F\nS\nAA\naa\nAO\nao\nAU\nau\nAV\nav\nAV\nav\nAY\nay\n"},
    {0xA740, "K\nk\nK\nk\nK\nk\nL\nl\nL\nl\nO\no\nO\no\nOO\noo\nP\np\nP\np\nP\np\nQ\nq\nQ\nq\n"},
    {0xA75E, "V\nv\nVY\nvy\n"},
    {0xA764, "TH\nth\nTH\nth\n"},
    {0xA771, "d\nl\nm\nn\nr\nR\nt\n"},
    {0xA779, "D\nd\nF\nf\n"},
    {0xA786, "T\nt\n"},
    {0xA790, "N\nn\nC\nc\n"},
    {0xA7A0, "G\ng\nK\nk\nN\nn\nR\nr\nS\ns\nH\n"},
    {0xF900, "qi\ngeng\nche\njia\nhua\nchuan\nju\ngui\ngui\nqi\njin\nla\nnai\nlan\nlai\nluo\nluo\nluo\nluo\nluo\nle\n"
     "luo\nlao\nluo\nluo\nlao\nluo\nluan\nluan\nlan\nlan\nlan\nluan\nlan\nlan\nlan\nlan\nla\nla\nla\nlang\n"
     "lang\nlang\nlang\nlang\nlai\nleng\nlao\nlu\nlu\nlu\nlu\nlao\nlu\nlu\nlu\nlu\nlu\nlu\nlu\nlu\nlu\nlu\n"
     "lu\nlu\nlun\nlong\nnong\nlong\nlong\nlao\nlei\nlu\nlei\nlei\nlu\nlou\nlei\nlou\nlei\nlu\nlou\nlei\nle\n"
     "lin\nling\nleng\nling\nling\nling\ndu\nna\nle\nnuo\ndan\nning\nnu\nlu\nyi\nbei\npan\nbian\nfu\nbu\nmi\n"
     "shu\nsuo\ncan\nsai\nsheng\nye\nshuo\nsha\nchen\nshen\nshi\nruo\nlue\nlue\nliang\nliang\nliang\nliang\n"
     "liang\nliang\nliang\nliang\nli\nlu\nnu\nlu\nlu\nlu\nli\nlu\nli\nli\nli\nli\nli\nli\nli\nnian\nlian\n"
     "lian\nnian\nlian\nlian\nlian\nnian\nlian\nlian\nnian\nlian\nlian\nlian\nlie\nlie\nyan\nlie\nlie\nshuo\n"
     "lian\nnian\nnian\nlian\nlian\nlie\nling\nling\nning\nling\nlian\nling\nying\nling\nling\nling\nling\n"
     "ling\nling\nli\nli\nli\nli\ne\nle\nliao\nliao\nniao\nliao\nle\nliao\nliao\nliao\nliao\nlong\nyun\nruan\n"
     "liu\nchou\nliu\nliu\nliu\nliu\nliu\nliu\nniu\nlei\nliu\nlu\nlu\nlun\nlun\nlun\nlun\nlu\nli\nli\nlu\n"
     "long\nli\nli\nlu\nyi\nli\nli\nni\nli\nli\nli\nli\nli\nli\nli\nni\nni\nlin\nlin\nlin\nlin\nlin\nlin\n"
     "lin\nlin\nlin\nlin\nli\nli\nli\nzhuang\nzhi\nshi\nshen\ncha\nci\nqie\ndu\nta\ntang\nzhai\ndong\nbao\n"
     "fu\nxing\njiang\njian\nkuo\nwu\nhu\n"},
    {0xFA10, "zhong\n"},
    {0xFA12, "qing\n"},
    {0xFA15, "xi\nzhu\nyi\nli\nshen\nxiang\nfu\njing\njing\nyu\n"},
    {0xFA20, "qiu\n"},
    {0xFA22, "zhu\n"},
    {0xFA25, "yi\ndou\n"},
    {0xFA2A, "fan\nsi\nguan\nhe\nlang\nli\nwu\nseng\nmian\nmian\nqin\nbei\nhe\ntan\nqi\nping\nmo\nceng\nche\nhui\n"
     "kai\nzeng\ncheng\nmin\nji\nshu\nmei\nhai\nzhu\nhan\nzhu\nzhao\nzuo\nbei\nshe\nzhi\nqi\nyou\nzu\nzhu\n"
     "huo\nzhen\ngu\ntu\njie\nlian\njin\nfan\nshu\nzhe\nchou\ncao\ncao\nzhe\nhe\nshi\nye\njin\nbin\nzeng\n"
     "chuo\nyi\nnan\nxiang\npin\nhui\n"},
    {0xFA6D, "guan\n"},
    {0xFA70, "bing\nkuang\nquan\nxing\nchong\nji\nyong\nshao\nhe\ntao\nhui\nwa\nzhong\nfen\nyan\nben\nbi\nci\nao\nyi\n"
     "cai\nyao\nwang\nshen\nyu\nzeng\nao\ncheng\ndai\nyu\nsou\nbing\nao\nqing\nlang\nwang\nzhang\ndai\nsha\n"
     "liu\nyin\nzi\nhan\njing\nzhu\nqiao\njue\nfan\nzhu\nzhen\nci\nhua\nguan\nwen\nyi\nsheng\nzhi\njuan\nzhe\n"
     "tian\ntiao\njie\nlei\ntao\nlian\nping\nzhe\nhuang\nhua\nyun\nqiang\nfu\nshi\ndiao\nzhu\nqing\nye\nnuo\n"
     "yu\njin\nbian\nzeng\nshu\nchi\nsou\nxing\nzhu\nnan\njing\nbai\nxiang\ne\npin\nzhen\ngui\n"},
    {0xFAD2, "he\nxie\njie\n"},
    {0xFAD6, "qian\nbeng\ne\npang\n"},
    {0xFB00, "ff\nfi\nfl\nffi\nffl\nst\nst\n"},
    {0xFB1D, "yi\n"},
    {0xFB1F, "yya\n'\n'\nd\nh\nk\nl\nm\nr\nt\n+\ns\ns\ns\ns\n'a\n'a\n"},
    {0xFB31, "b\ng\nd\nh\nw\nz\n"},
    {0xFB38, "t\ny\nk\nk\nl\n"},
    {0xFB3E, "m\n"},
    {0xFB40, "n\ns\n"},
    {0xFB43, "p\np\n"},
    {0xFB46, "z\nq\nr\ns\nt\nwo\nb\nk\np\n'l\n"},
    {0xFB56, "p\np\np\np\n"},
    {0xFB6A, "v\nv\nv\nv\n"},
    {0xFB7A, "ch\nch\nch\nch\n"},
    {0xFB8A, "zh\nzh\n"},
    {0xFB8E, "k\nk\nk\nk\ng\ng\ng\ng\n"},
    {0xFBD3, "ng\nng\nng\nng\n"},
    {0xFBDE, "v\nv\n"},
    {0xFBE8, "y\ny\nya\nya\n"},
    {0xFBEE, "yw\nyw\n"},
    {0xFBF9, "yy\nyy\nyy\ny\ny\ny\ny\nyj\nyh\nym\nyy\nyy\nbj\nbh\nbkh\nbm\nby\nby\ntj\nth\ntkh\ntm\nty\nty\nthj\nthm\n"
     "thy\nthy\njh\njm\nhj\nhm\nkhj\nkhh\nkhm\nsj\nsh\nskh\nsm\nsh\nsm\ndj\ndh\ndkh\ndm\nth\ntm\nzm\n"},
    {0xFC2B, "ghj\nghm\nfj\nfh\nfkh\nfm\nfy\nfy\nqh\nqm\nqy\nqy\nka\nkj\nkh\nkkh\nkl\nkm\nky\nky\nlj\nlh\nlkh\nlm\n"
     "ly\nly\nmj\nmh\nmkh\nmm\nmy\nmy\nnj\nnh\nnkh\nnm\nny\nny\nhj\nhm\nhy\nhy\nyj\nyh\nykh\nym\nyy\nyy\ndh\n"
     "r\ny\n"},
    {0xFC60, " a\n u\n i\n"},
    {0xFC64, "yr\nyz\nym\nyn\nyy\nyy\nbr\nbz\nbm\nbn\nby\nby\ntr\ntz\ntm\ntn\nty\nty\nthr\nthz\nthm\nthn\nthy\nthy\n"
     "fy\nfy\nqy\nqy\nka\nkl\nkm\nky\nky\nlm\nly\nly\nma\nmm\nnr\nnz\nnm\nnn\nny\nny\ny\nyr\nyz\nym\nyn\nyy\n"
     "yy\nyj\nyh\nykh\nym\nyh\nbj\nbh\nbkh\nbm\nbh\ntj\nth\ntkh\ntm\nth\nthm\njh\njm\nhj\nhm\nkhj\nkhm\nsj\n"
     "sh\nskh\nsm\nsh\nskh\nsm\ndj\ndh\ndkh\ndm\nth\nzm\n"},
    {0xFCBC, "ghj\nghm\nfj\nfh\nfkh\nfm\nqh\nqm\nkj\nkh\nkkh\nkl\nkm\nlj\nlh\nlkh\nlm\nlh\nmj\nmh\nmkh\nmm\nnj\nnh\n"
     "nkh\nnm\nnh\nhj\nhm\nh\nyj\nyh\nykh\nym\nyh\nym\nyh\nbm\nbh\ntm\nth\nthm\nthh\nsm\nsh\nshm\nshh\nkl\n"
     "km\nlm\nnm\nnh\nym\nyh\na\nu\ni\nty\nty\n"},
    {0xFCF9, "ghy\nghy\nsy\nsy\nshy\nshy\nhy\nhy\njy\njy\nkhy\nkhy\nsy\nsy\ndy\ndy\nshj\nshh\nshkh\nshm\nshr\nsr\nsr\n"
     "dr\nty\nty\n"},
    {0xFD15, "ghy\nghy\nsy\nsy\nshy\nshy\nhy\nhy\njy\njy\nkhy\nkhy\nsy\nsy\ndy\ndy\nshj\nshh\nshkh\nshm\nshr\nsr\nsr\n"
     "dr\nshj\nshh\nshkh\nshm\nsh\nshh\ntm\nsj\nsh\nskh\nshj\nshh\nshkh\ntm\nzm\n"},
    {0xFD50, "tjm\nthj\nthj\nthm\ntkhm\ntmj\ntmh\ntmkh\njmh\njmh\nhmy\nhmy\nshj\nsjh\nsjy\nsmh\nsmh\nsmj\nsmm\nsmm\n"
     "shh\nshh\nsmm\nshhm\nshhm\nshjy\nshmkh\nshmkh\nshmm\nshmm\ndhy\ndkhm\ndkhm\ntmh\ntmh\ntmm\ntmy\n"},
    {0xFD79, "ghmm\nghmy\nghmy\nfkhm\nfkhm\nqmh\nqmm\nlhm\nlhy\nlhy\nljj\nljj\nlkhm\nlkhm\nlmh\nlmh\nmhj\nmhm\nmhy\n"
     "mjh\nmjm\nmkhj\nmkhm\n"},
    {0xFD92, "mjkh\nhmj\nhmm\nnhm\nnhy\nnjm\nnjm\nnjy\nnmy\nnmy\nymm\nymm\nbkhy\ntjy\ntjy\ntkhy\ntkhy\ntmy\ntmy\njmy\n"
     "jhy\njmy\nskhy\nshy\nshhy\ndhy\nljy\nlmy\nyhy\nyjy\nymy\nmmy\nqmy\nnhy\nqmh\nlhm\n"},
    {0xFDB7, "kmy\nnjh\nmkhy\nljm\nkmm\nljm\nnjh\njhy\nhjy\nmjy\nfmy\nbhy\nkmm\n"},
    {0xFDC5, "smm\nskhy\nnjy\n"},
    {0xFDF2, "allh\nakbr\nmhmd\n"},
    {0xFDF6, "rswl\n"},
    {0xFDF8, "wslm\nsly\n"},
    {0xFDFB, "jl jlalh\nryal\n"},
    {0xFE10, ",\n,\n.\n:\n;\n!\n\?\n"},
    {0xFE19, "...\n"},
    {0xFE30, "..\n-\n-\n"},
    {0xFE35, "(\n)\n{\n}\n[\n]\n"},
    {0xFE3D, "<<\n>>\n<\n>\n"},
    {0xFE47, "[\n]\n"},
    {0xFE50, ",\n,\n.\n"},
    {0xFE54, ";\n:\n\?\n!\n-\n(\n)\n{\n}\n[\n]\n#\n&\n*\n+\n-\n<\n>\n=\n"},
    {0xFE68, "\\\n$\n%\n@\n"},
    {0xFE76, " a\na\n u\nu\n i\ni\n"},
    {0xFE81, "a\na\na\na\nw\nw\na\na\ny\ny\ny\ny\na\na\nb\nb\nb\nb\nt\nt\nt\nt\nt\nt\nth\nth\nth\nth\nj\nj\nj\nj\nh\n"
     "h\nh\nh\nkh\nkh\nkh\nkh\nd\nd\ndh\ndh\nr\nr\nz\nz\ns\ns\ns\ns\nsh\nsh\nsh\nsh\ns\ns\ns\ns\nd\nd\nd\nd\n"
     "t\nt\nt\nt\nz\nz\nz\nz\n"},
    {0xFECD, "gh\ngh\ngh\ngh\nf\nf\nf\nf\nq\nq\nq\nq\nk\nk\nk\nk\nl\nl\nl\nl\nm\nm\nm\nm\nn\nn\nn\nn\nh\nh\nh\nh\nw\n"
     "w\ny\ny\ny\ny\ny\ny\nla\nla\nla\nla\nla\nla\nla\nla\n"},
    {0xFF01, "!\n\"\n#\n$\n%\n&\n'\n(\n)\n*\n+\n,\n-\n.\n/\n0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n:\n;\n<\n=\n>\n\?\n@\nA\nB\n"
     "C\nD\nE\nF\nG\nH\nI\nJ\nK\nL\nM\nN\nO\nP\nQ\nR\nS\nT\nU\nV\nW\nX\nY\nZ\n[\n\\\n]\n^\n_\n`\na\nb\nc\nd\n"
     "e\nf\ng\nh\ni\nj\nk\nl\nm\nn\no\np\nq\nr\ns\nt\nu\nv\nw\nx\ny\nz\n{\n|\n}\n~\n((\n))\n.\n"},
    {0xFF64, ",\n"},
    {0xFF66, "wo\n~a\n~i\n~u\n~e\n~o\n~ya\n~yu\n~yo\n~tsu\n"},
    {0xFF71, "a\ni\nu\ne\no\nka\nki\nku\nke\nko\nsa\nshi\nsu\nse\nso\nta\nchi\ntsu\nte\nto\nna\nni\nnu\nne\nno\nha\n"
     "hi\nfu\nhe\nho\nma\nmi\nmu\nme\nmo\nya\nyu\nyo\nra\nri\nru\nre\nro\nwa\nn\n"},
    {0xFFA1, "g\nkk\ngs\nn\nnj\nnh\nd\ntt\nl\nlg\nlm\nlb\nls\nlt\nlp\n"},
    {0xFFB1, "m\nb\npp\n"},
    {0xFFB5, "s\nss\n"},
    {0xFFB8, "j\njj\nch\nk\nt\np\nh\n"},
    {0xFFC2, "a\nae\nya\nyae\neo\ne\n"},
    {0xFFCA, "yeo\nye\no\nwa\nwae\noe\n"},
    {0xFFD2, "yo\nu\nwo\nwe\nwi\nyu\n"},
    {0xFFDA, "eu\nui\ni\n"},
    {0xFFE9, "<-\n"},
    {0xFFEB, "->\n"},
};
struct LatinPair {
  char16_t first, second;
  const char* text;
};
inline constexpr LatinPair kLatinPairs[] = {
    {0x0386, 0x0387, "A:"}, {0x0387, 0x0386, ":A"}, {0x0387, 0x0388, ":E"}, {0x0387, 0x0389, ":E"},
    {0x0387, 0x038A, ":I"}, {0x0387, 0x038C, ":O"}, {0x0387, 0x038E, ":Y"}, {0x0387, 0x038F, ":O"},
    {0x0387, 0x0390, ":i"}, {0x0387, 0x0391, ":A"}, {0x0387, 0x0392, ":B"}, {0x0387, 0x0393, ":G"},
    {0x0387, 0x0394, ":D"}, {0x0387, 0x0395, ":E"}, {0x0387, 0x0396, ":Z"}, {0x0387, 0x0397, ":E"},
    {0x0387, 0x0398, ":TH"}, {0x0387, 0x0399, ":I"}, {0x0387, 0x039A, ":K"}, {0x0387, 0x039B, ":L"},
    {0x0387, 0x039C, ":M"}, {0x0387, 0x039D, ":N"}, {0x0387, 0x039E, ":X"}, {0x0387, 0x039F, ":O"},
    {0x0387, 0x03A0, ":P"}, {0x0387, 0x03A1, ":R"}, {0x0387, 0x03A3, ":S"}, {0x0387, 0x03A4, ":T"},
    {0x0387, 0x03A5, ":Y"}, {0x0387, 0x03A6, ":PH"}, {0x0387, 0x03A7, ":CH"}, {0x0387, 0x03A8, ":PS"},
    {0x0387, 0x03A9, ":O"}, {0x0387, 0x03AA, ":I"}, {0x0387, 0x03AB, ":Y"}, {0x0387, 0x03AC, ":a"},
    {0x0387, 0x03AD, ":e"}, {0x0387, 0x03AE, ":e"}, {0x0387, 0x03AF, ":i"}, {0x0387, 0x03B0, ":y"},
    {0x0387, 0x03B1, ":a"}, {0x0387, 0x03B2, ":b"}, {0x0387, 0x03B3, ":g"}, {0x0387, 0x03B4, ":d"},
    {0x0387, 0x03B5, ":e"}, {0x0387, 0x03B6, ":z"}, {0x0387, 0x03B7, ":e"}, {0x0387, 0x03B8, ":th"},
    {0x0387, 0x03B9, ":i"}, {0x0387, 0x03BA, ":k"}, {0x0387, 0x03BB, ":l"}, {0x0387, 0x03BC, ":m"},
    {0x0387, 0x03BD, ":n"}, {0x0387, 0x03BE, ":x"}, {0x0387, 0x03BF, ":o"}, {0x0387, 0x03C0, ":p"},
    {0x0387, 0x03C1, ":r"}, {0x0387, 0x03C2, ":s"}, {0x0387, 0x03C3, ":s"}, {0x0387, 0x03C4, ":t"},
    {0x0387, 0x03C5, ":y"}, {0x0387, 0x03C6, ":ph"}, {0x0387, 0x03C7, ":ch"}, {0x0387, 0x03C8, ":ps"},
    {0x0387, 0x03C9, ":o"}, {0x0387, 0x03CA, ":i"}, {0x0387, 0x03CB, ":y"}, {0x0387, 0x03CC, ":o"},
    {0x0387, 0x03CD, ":y"}, {0x0387, 0x03CE, ":o"}, {0x0388, 0x0387, "E:"}, {0x0389, 0x0387, "E:"},
    {0x038A, 0x0387, "I:"}, {0x038C, 0x0387, "O:"}, {0x038E, 0x0387, "Y:"}, {0x038F, 0x0387, "O:"},
    {0x0390, 0x0387, "i:"}, {0x0391, 0x0387, "A:"}, {0x0391, 0x038E, "AU"}, {0x0391, 0x03A5, "AU"},
    {0x0391, 0x03AB, "AU"}, {0x0391, 0x03B0, "Au"}, {0x0391, 0x03C5, "Au"}, {0x0391, 0x03CB, "Au"},
    {0x0391, 0x03CD, "Au"}, {0x0392, 0x0387, "B:"}, {0x0393, 0x0387, "G:"}, {0x0393, 0x0393, "NG"},
    {0x0393, 0x039A, "NK"}, {0x0393, 0x039E, "NX"}, {0x0393, 0x03A7, "NCH"}, {0x0393, 0x03B3, "Ng"},
    {0x0393, 0x03BA, "Nk"}, {0x0393, 0x03BE, "Nx"}, {0x0393, 0x03C7, "Nch"}, {0x0394, 0x0387, "D:"},
    {0x0395, 0x0387, "E:"}, {0x0395, 0x038E, "EU"}, {0x0395, 0x03A5, "EU"}, {0x0395, 0x03AB, "EU"},
    {0x0395, 0x03B0, "Eu"}, {0x0395, 0x03C5, "Eu"}, {0x0395, 0x03CB, "Eu"}, {0x0395, 0x03CD, "Eu"},
    {0x0396, 0x0387, "Z:"}, {0x0397, 0x0387, "E:"}, {0x0398, 0x0387, "TH:"}, {0x0398, 0x0390, "Thi"},
    {0x0398, 0x03AC, "Tha"}, {0x0398, 0x03AD, "The"}, {0x0398, 0x03AE, "The"}, {0x0398, 0x03AF, "Thi"},
    {0x0398, 0x03B0, "Thy"}, {0x0398, 0x03B1, "Tha"}, {0x0398, 0x03B2, "Thb"}, {0x0398, 0x03B3, "Thg"},
    {0x0398, 0x03B4, "Thd"}, {0x0398, 0x03B5, "The"}, {0x0398, 0x03B6, "Thz"}, {0x0398, 0x03B7, "The"},
    {0x0398, 0x03B8, "Thth"}, {0x0398, 0x03B9, "Thi"}, {0x0398, 0x03BA, "Thk"}, {0x0398, 0x03BB, "Thl"},
    {0x0398, 0x03BC, "Thm"}, {0x0398, 0x03BD, "Thn"}, {0x0398, 0x03BE, "Thx"}, {0x0398, 0x03BF, "Tho"},
    {0x0398, 0x03C0, "Thp"}, {0x0398, 0x03C1, "Thr"}, {0x0398, 0x03C2, "Ths"}, {0x0398, 0x03C3, "Ths"},
    {0x0398, 0x03C4, "Tht"}, {0x0398, 0x03C5, "Thy"}, {0x0398, 0x03C6, "Thph"}, {0x0398, 0x03C7, "Thch"},
    {0x0398, 0x03C8, "Thps"}, {0x0398, 0x03C9, "Tho"}, {0x0398, 0x03CA, "Thi"}, {0x0398, 0x03CB, "Thy"},
    {0x0398, 0x03CC, "Tho"}, {0x0398, 0x03CD, "Thy"}, {0x0398, 0x03CE, "Tho"}, {0x0399, 0x0387, "I:"},
    {0x0399, 0x038E, "IU"}, {0x0399, 0x03A5, "IU"}, {0x0399, 0x03AB, "IU"}, {0x0399, 0x03B0, "Iu"},
    {0x0399, 0x03C5, "Iu"}, {0x0399, 0x03CB, "Iu"}, {0x0399, 0x03CD, "Iu"}, {0x039A, 0x0387, "K:"},
    {0x039B, 0x0387, "L:"}, {0x039C, 0x0387, "M:"}, {0x039D, 0x0387, "N:"}, {0x039E, 0x0387, "X:"},
    {0x039F, 0x0387, "O:"}, {0x039F, 0x038E, "OU"}, {0x039F, 0x03A5, "OU"}, {0x039F, 0x03AB, "OU"},
    {0x039F, 0x03B0, "Ou"}, {0x039F, 0x03C5, "Ou"}, {0x039F, 0x03CB, "Ou"}, {0x039F, 0x03CD, "Ou"},
    {0x03A0, 0x0387, "P:"}, {0x03A1, 0x0387, "R:"}, {0x03A3, 0x0387, "S:"}, {0x03A4, 0x0387, "T:"},
    {0x03A5, 0x0387, "Y:"}, {0x03A5, 0x038E, "YU"}, {0x03A5, 0x03A5, "YU"}, {0x03A5, 0x03AB, "YU"},
    {0x03A5, 0x03B0, "Yu"}, {0x03A5, 0x03C5, "Yu"}, {0x03A5, 0x03CB, "Yu"}, {0x03A5, 0x03CD, "Yu"},
    {0x03A6, 0x0387, "PH:"}, {0x03A6, 0x0390, "Phi"}, {0x03A6, 0x03AC, "Pha"}, {0x03A6, 0x03AD, "Phe"},
    {0x03A6, 0x03AE, "Phe"}, {0x03A6, 0x03AF, "Phi"}, {0x03A6, 0x03B0, "Phy"}, {0x03A6, 0x03B1, "Pha"},
    {0x03A6, 0x03B2, "Phb"}, {0x03A6, 0x03B3, "Phg"}, {0x03A6, 0x03B4, "Phd"}, {0x03A6, 0x03B5, "Phe"},
    {0x03A6, 0x03B6, "Phz"}, {0x03A6, 0x03B7, "Phe"}, {0x03A6, 0x03B8, "Phth"}, {0x03A6, 0x03B9, "Phi"},
    {0x03A6, 0x03BA, "Phk"}, {0x03A6, 0x03BB, "Phl"}, {0x03A6, 0x03BC, "Phm"}, {0x03A6, 0x03BD, "Phn"},
    {0x03A6, 0x03BE, "Phx"}, {0x03A6, 0x03BF, "Pho"}, {0x03A6, 0x03C0, "Php"}, {0x03A6, 0x03C1, "Phr"},
    {0x03A6, 0x03C2, "Phs"}, {0x03A6, 0x03C3, "Phs"}, {0x03A6, 0x03C4, "Pht"}, {0x03A6, 0x03C5, "Phy"},
    {0x03A6, 0x03C6, "Phph"}, {0x03A6, 0x03C7, "Phch"}, {0x03A6, 0x03C8, "Phps"}, {0x03A6, 0x03C9, "Pho"},
    {0x03A6, 0x03CA, "Phi"}, {0x03A6, 0x03CB, "Phy"}, {0x03A6, 0x03CC, "Pho"}, {0x03A6, 0x03CD, "Phy"},
    {0x03A6, 0x03CE, "Pho"}, {0x03A7, 0x0387, "CH:"}, {0x03A7, 0x0390, "Chi"}, {0x03A7, 0x03AC, "Cha"},
    {0x03A7, 0x03AD, "Che"}, {0x03A7, 0x03AE, "Che"}, {0x03A7, 0x03AF, "Chi"}, {0x03A7, 0x03B0, "Chy"},
    {0x03A7, 0x03B1, "Cha"}, {0x03A7, 0x03B2, "Chb"}, {0x03A7, 0x03B3, "Chg"}, {0x03A7, 0x03B4, "Chd"},
    {0x03A7, 0x03B5, "Che"}, {0x03A7, 0x03B6, "Chz"}, {0x03A7, 0x03B7, "Che"}, {0x03A7, 0x03B8, "Chth"},
    {0x03A7, 0x03B9, "Chi"}, {0x03A7, 0x03BA, "Chk"}, {0x03A7, 0x03BB, "Chl"}, {0x03A7, 0x03BC, "Chm"},
    {0x03A7, 0x03BD, "Chn"}, {0x03A7, 0x03BE, "Chx"}, {0x03A7, 0x03BF, "Cho"}, {0x03A7, 0x03C0, "Chp"},
    {0x03A7, 0x03C1, "Chr"}, {0x03A7, 0x03C2, "Chs"}, {0x03A7, 0x03C3, "Chs"}, {0x03A7, 0x03C4, "Cht"},
    {0x03A7, 0x03C5, "Chy"}, {0x03A7, 0x03C6, "Chph"}, {0x03A7, 0x03C7, "Chch"}, {0x03A7, 0x03C8, "Chps"},
    {0x03A7, 0x03C9, "Cho"}, {0x03A7, 0x03CA, "Chi"}, {0x03A7, 0x03CB, "Chy"}, {0x03A7, 0x03CC, "Cho"},
    {0x03A7, 0x03CD, "Chy"}, {0x03A7, 0x03CE, "Cho"}, {0x03A8, 0x0387, "PS:"}, {0x03A8, 0x0390, "Psi"},
    {0x03A8, 0x03AC, "Psa"}, {0x03A8, 0x03AD, "Pse"}, {0x03A8, 0x03AE, "Pse"}, {0x03A8, 0x03AF, "Psi"},
    {0x03A8, 0x03B0, "Psy"}, {0x03A8, 0x03B1, "Psa"}, {0x03A8, 0x03B2, "Psb"}, {0x03A8, 0x03B3, "Psg"},
    {0x03A8, 0x03B4, "Psd"}, {0x03A8, 0x03B5, "Pse"}, {0x03A8, 0x03B6, "Psz"}, {0x03A8, 0x03B7, "Pse"},
    {0x03A8, 0x03B8, "Psth"}, {0x03A8, 0x03B9, "Psi"}, {0x03A8, 0x03BA, "Psk"}, {0x03A8, 0x03BB, "Psl"},
    {0x03A8, 0x03BC, "Psm"}, {0x03A8, 0x03BD, "Psn"}, {0x03A8, 0x03BE, "Psx"}, {0x03A8, 0x03BF, "Pso"},
    {0x03A8, 0x03C0, "Psp"}, {0x03A8, 0x03C1, "Psr"}, {0x03A8, 0x03C2, "Pss"}, {0x03A8, 0x03C3, "Pss"},
    {0x03A8, 0x03C4, "Pst"}, {0x03A8, 0x03C5, "Psy"}, {0x03A8, 0x03C6, "Psph"}, {0x03A8, 0x03C7, "Psch"},
    {0x03A8, 0x03C8, "Psps"}, {0x03A8, 0x03C9, "Pso"}, {0x03A8, 0x03CA, "Psi"}, {0x03A8, 0x03CB, "Psy"},
    {0x03A8, 0x03CC, "Pso"}, {0x03A8, 0x03CD, "Psy"}, {0x03A8, 0x03CE, "Pso"}, {0x03A9, 0x0387, "O:"},
    {0x03AA, 0x0387, "I:"}, {0x03AB, 0x0387, "Y:"}, {0x03AC, 0x0387, "a:"}, {0x03AD, 0x0387, "e:"},
    {0x03AE, 0x0387, "e:"}, {0x03AF, 0x0387, "i:"}, {0x03B0, 0x0387, "y:"}, {0x03B1, 0x0387, "a:"},
    {0x03B1, 0x038E, "aU"}, {0x03B1, 0x03A5, "aU"}, {0x03B1, 0x03AB, "aU"}, {0x03B1, 0x03B0, "au"},
    {0x03B1, 0x03C5, "au"}, {0x03B1, 0x03CB, "au"}, {0x03B1, 0x03CD, "au"}, {0x03B2, 0x0387, "b:"},
    {0x03B3, 0x0387, "g:"}, {0x03B3, 0x0393, "nG"}, {0x03B3, 0x039A, "nK"}, {0x03B3, 0x039E, "nX"},
    {0x03B3, 0x03A7, "nCH"}, {0x03B3, 0x03B3, "ng"}, {0x03B3, 0x03BA, "nk"}, {0x03B3, 0x03BE, "nx"},
    {0x03B3, 0x03C7, "nch"}, {0x03B4, 0x0387, "d:"}, {0x03B5, 0x0387, "e:"}, {0x03B5, 0x038E, "eU"},
    {0x03B5, 0x03A5, "eU"}, {0x03B5, 0x03AB, "eU"}, {0x03B5, 0x03B0, "eu"}, {0x03B5, 0x03C5, "eu"},
    {0x03B5, 0x03CB, "eu"}, {0x03B5, 0x03CD, "eu"}, {0x03B6, 0x0387, "z:"}, {0x03B7, 0x0387, "e:"},
    {0x03B8, 0x0387, "th:"}, {0x03B9, 0x0387, "i:"}, {0x03B9, 0x038E, "iU"}, {0x03B9, 0x03A5, "iU"},
    {0x03B9, 0x03AB, "iU"}, {0x03B9, 0x03B0, "iu"}, {0x03B9, 0x03C5, "iu"}, {0x03B9, 0x03CB, "iu"},
    {0x03B9, 0x03CD, "iu"}, {0x03BA, 0x0387, "k:"}, {0x03BB, 0x0387, "l:"}, {0x03BC, 0x0387, "m:"},
    {0x03BD, 0x0387, "n:"}, {0x03BE, 0x0387, "x:"}, {0x03BF, 0x0387, "o:"}, {0x03BF, 0x038E, "oU"},
    {0x03BF, 0x03A5, "oU"}, {0x03BF, 0x03AB, "oU"}, {0x03BF, 0x03B0, "ou"}, {0x03BF, 0x03C5, "ou"},
    {0x03BF, 0x03CB, "ou"}, {0x03BF, 0x03CD, "ou"}, {0x03C0, 0x0387, "p:"}, {0x03C1, 0x0387, "r:"},
    {0x03C2, 0x0387, "s:"}, {0x03C3, 0x0387, "s:"}, {0x03C4, 0x0387, "t:"}, {0x03C5, 0x0387, "y:"},
    {0x03C5, 0x038E, "yU"}, {0x03C5, 0x03A5, "yU"}, {0x03C5, 0x03AB, "yU"}, {0x03C5, 0x03B0, "yu"},
    {0x03C5, 0x03C5, "yu"}, {0x03C5, 0x03CB, "yu"}, {0x03C5, 0x03CD, "yu"}, {0x03C6, 0x0387, "ph:"},
    {0x03C7, 0x0387, "ch:"}, {0x03C8, 0x0387, "ps:"}, {0x03C9, 0x0387, "o:"}, {0x03CA, 0x0387, "i:"},
    {0x03CB, 0x0387, "y:"}, {0x03CC, 0x0387, "o:"}, {0x03CD, 0x0387, "y:"}, {0x03CE, 0x0387, "o:"},
    {0x0400, 0x044C, "E'"}, {0x0401, 0x044C, "E'"}, {0x0402, 0x044C, "D'"}, {0x0403, 0x044C, "G'"},
    {0x0404, 0x044C, "E'"}, {0x0405, 0x044C, "Z'"}, {0x0406, 0x044C, "I'"}, {0x0407, 0x044C, "I'"},
    {0x0408, 0x044C, "J'"}, {0x0409, 0x044C, "L'"}, {0x040A, 0x044C, "N'"}, {0x040B, 0x044C, "C'"},
    {0x040C, 0x044C, "K'"}, {0x040D, 0x044C, "I'"}, {0x040E, 0x044C, "U'"}, {0x040F, 0x044C, "D'"},
    {0x0410, 0x044C, "A'"}, {0x0411, 0x044C, "B'"}, {0x0412, 0x044C, "V'"}, {0x0413, 0x044C, "G'"},
    {0x0414, 0x044C, "D'"}, {0x0415, 0x044C, "E'"}, {0x0416, 0x044C, "Z'"}, {0x0417, 0x044C, "Z'"},
    {0x0418, 0x044C, "I'"}, {0x0419, 0x044C, "J'"}, {0x041A, 0x044C, "K'"}, {0x041B, 0x044C, "L'"},
    {0x041C, 0x044C, "M'"}, {0x041D, 0x044C, "N'"}, {0x041E, 0x044C, "O'"}, {0x041F, 0x044C, "P'"},
    {0x0420, 0x044C, "R'"}, {0x0421, 0x044C, "S'"}, {0x0422, 0x044C, "T'"}, {0x0423, 0x044C, "U'"},
    {0x0424, 0x044C, "F'"}, {0x0425, 0x044C, "H'"}, {0x0426, 0x044C, "C'"}, {0x0427, 0x044C, "C'"},
    {0x0428, 0x044C, "S'"}, {0x0429, 0x044C, "S'"}, {0x042B, 0x044C, "Y'"}, {0x042D, 0x044C, "E'"},
    {0x042E, 0x044C, "U'"}, {0x042F, 0x044C, "A'"}, {0x0430, 0x044C, "a'"}, {0x0431, 0x044C, "b'"},
    {0x0432, 0x044C, "v'"}, {0x0433, 0x044C, "g'"}, {0x0434, 0x044C, "d'"}, {0x0435, 0x044C, "e'"},
    {0x0436, 0x044C, "z'"}, {0x0437, 0x044C, "z'"}, {0x0438, 0x044C, "i'"}, {0x0439, 0x044C, "j'"},
    {0x043A, 0x044C, "k'"}, {0x043B, 0x044C, "l'"}, {0x043C, 0x044C, "m'"}, {0x043D, 0x044C, "n'"},
    {0x043E, 0x044C, "o'"}, {0x043F, 0x044C, "p'"}, {0x0440, 0x044C, "r'"}, {0x0441, 0x044C, "s'"},
    {0x0442, 0x044C, "t'"}, {0x0443, 0x044C, "u'"}, {0x0444, 0x044C, "f'"}, {0x0445, 0x044C, "h'"},
    {0x0446, 0x044C, "c'"}, {0x0447, 0x044C, "c'"}, {0x0448, 0x044C, "s'"}, {0x0449, 0x044C, "s'"},
    {0x044A, 0x044C, "\"'"}, {0x044B, 0x044C, "y'"}, {0x044C, 0x0400, "'E"}, {0x044C, 0x0401, "'E"},
    {0x044C, 0x0402, "'D"}, {0x044C, 0x0403, "'G"}, {0x044C, 0x0404, "'E"}, {0x044C, 0x0405, "'Z"},
    {0x044C, 0x0406, "'I"}, {0x044C, 0x0407, "'I"}, {0x044C, 0x0408, "'J"}, {0x044C, 0x0409, "'L"},
    {0x044C, 0x040A, "'N"}, {0x044C, 0x040B, "'C"}, {0x044C, 0x040C, "'K"}, {0x044C, 0x040D, "'I"},
    {0x044C, 0x040E, "'U"}, {0x044C, 0x040F, "'D"}, {0x044C, 0x0410, "'A"}, {0x044C, 0x0411, "'B"},
    {0x044C, 0x0412, "'V"}, {0x044C, 0x0413, "'G"}, {0x044C, 0x0414, "'D"}, {0x044C, 0x0415, "'E"},
    {0x044C, 0x0416, "'Z"}, {0x044C, 0x0417, "'Z"}, {0x044C, 0x0418, "'I"}, {0x044C, 0x0419, "'J"},
    {0x044C, 0x041A, "'K"}, {0x044C, 0x041B, "'L"}, {0x044C, 0x041C, "'M"}, {0x044C, 0x041D, "'N"},
    {0x044C, 0x041E, "'O"}, {0x044C, 0x041F, "'P"}, {0x044C, 0x0420, "'R"}, {0x044C, 0x0421, "'S"},
    {0x044C, 0x0422, "'T"}, {0x044C, 0x0423, "'U"}, {0x044C, 0x0424, "'F"}, {0x044C, 0x0425, "'H"},
    {0x044C, 0x0426, "'C"}, {0x044C, 0x0427, "'C"}, {0x044C, 0x0428, "'S"}, {0x044C, 0x0429, "'S"},
    {0x044C, 0x042B, "'Y"}, {0x044C, 0x042D, "'E"}, {0x044C, 0x042E, "'U"}, {0x044C, 0x042F, "'A"},
    {0x044C, 0x0430, "'a"}, {0x044C, 0x0431, "'b"}, {0x044C, 0x0432, "'v"}, {0x044C, 0x0433, "'g"},
    {0x044C, 0x0434, "'d"}, {0x044C, 0x0435, "'e"}, {0x044C, 0x0436, "'z"}, {0x044C, 0x0437, "'z"},
    {0x044C, 0x0438, "'i"}, {0x044C, 0x0439, "'j"}, {0x044C, 0x043A, "'k"}, {0x044C, 0x043B, "'l"},
    {0x044C, 0x043C, "'m"}, {0x044C, 0x043D, "'n"}, {0x044C, 0x043E, "'o"}, {0x044C, 0x043F, "'p"},
    {0x044C, 0x0440, "'r"}, {0x044C, 0x0441, "'s"}, {0x044C, 0x0442, "'t"}, {0x044C, 0x0443, "'u"},
    {0x044C, 0x0444, "'f"}, {0x044C, 0x0445, "'h"}, {0x044C, 0x0446, "'c"}, {0x044C, 0x0447, "'c"},
    {0x044C, 0x0448, "'s"}, {0x044C, 0x0449, "'s"}, {0x044C, 0x044A, "'\""}, {0x044C, 0x044B, "'y"},
    {0x044C, 0x044C, "''"}, {0x044C, 0x044D, "'e"}, {0x044C, 0x044E, "'u"}, {0x044C, 0x044F, "'a"},
    {0x044C, 0x0450, "'e"}, {0x044C, 0x0451, "'e"}, {0x044C, 0x0452, "'d"}, {0x044C, 0x0453, "'g"},
    {0x044C, 0x0454, "'e"}, {0x044C, 0x0455, "'z"}, {0x044C, 0x0456, "'i"}, {0x044C, 0x0457, "'i"},
    {0x044C, 0x0458, "'j"}, {0x044C, 0x0459, "'l"}, {0x044C, 0x045A, "'n"}, {0x044C, 0x045B, "'c"},
    {0x044C, 0x045C, "'k"}, {0x044C, 0x045D, "'i"}, {0x044C, 0x045E, "'u"}, {0x044C, 0x045F, "'d"},
    {0x044D, 0x044C, "e'"}, {0x044E, 0x044C, "u'"}, {0x044F, 0x044C, "a'"}, {0x0450, 0x044C, "e'"},
    {0x0451, 0x044C, "e'"}, {0x0452, 0x044C, "d'"}, {0x0453, 0x044C, "g'"}, {0x0454, 0x044C, "e'"},
    {0x0455, 0x044C, "z'"}, {0x0456, 0x044C, "i'"}, {0x0457, 0x044C, "i'"}, {0x0458, 0x044C, "j'"},
    {0x0459, 0x044C, "l'"}, {0x045A, 0x044C, "n'"}, {0x045B, 0x044C, "c'"}, {0x045C, 0x044C, "k'"},
    {0x045D, 0x044C, "i'"}, {0x045E, 0x044C, "u'"}, {0x045F, 0x044C, "d'"}, {0x0531, 0x0539, "AT'"},
    {0x0531, 0x0549, "AC'"}, {0x0531, 0x0551, "AC'"}, {0x0531, 0x0553, "AP'"}, {0x0531, 0x0554, "AK'"},
    {0x0531, 0x0569, "At'"}, {0x0531, 0x0579, "Ac'"}, {0x0531, 0x0581, "Ac'"}, {0x0531, 0x0583, "Ap'"},
    {0x0531, 0x0584, "Ak'"}, {0x0532, 0x0539, "BT'"}, {0x0532, 0x0549, "BC'"}, {0x0532, 0x0551, "BC'"},
    {0x0532, 0x0553, "BP'"}, {0x0532, 0x0554, "BK'"}, {0x0532, 0x0569, "Bt'"}, {0x0532, 0x0579, "Bc'"},
    {0x0532, 0x0581, "Bc'"}, {0x0532, 0x0583, "Bp'"}, {0x0532, 0x0584, "Bk'"}, {0x0533, 0x0539, "GT'"},
    {0x0533, 0x0549, "GC'"}, {0x0533, 0x0551, "GC'"}, {0x0533, 0x0553, "GP'"}, {0x0533, 0x0554, "GK'"},
    {0x0533, 0x0569, "Gt'"}, {0x0533, 0x0579, "Gc'"}, {0x0533, 0x0581, "Gc'"}, {0x0533, 0x0583, "Gp'"},
    {0x0533, 0x0584, "Gk'"}, {0x0534, 0x0539, "DT'"}, {0x0534, 0x0549, "DC'"}, {0x0534, 0x0551, "DC'"},
    {0x0534, 0x0553, "DP'"}, {0x0534, 0x0554, "DK'"}, {0x0534, 0x0569, "Dt'"}, {0x0534, 0x0579, "Dc'"},
    {0x0534, 0x0581, "Dc'"}, {0x0534, 0x0583, "Dp'"}, {0x0534, 0x0584, "Dk'"}, {0x0535, 0x0539, "ET'"},
    {0x0535, 0x0549, "EC'"}, {0x0535, 0x0551, "EC'"}, {0x0535, 0x0552, "EV"}, {0x0535, 0x0553, "EP'"},
    {0x0535, 0x0554, "EK'"}, {0x0535, 0x0569, "Et'"}, {0x0535, 0x0579, "Ec'"}, {0x0535, 0x0581, "Ec'"},
    {0x0535, 0x0583, "Ep'"}, {0x0535, 0x0584, "Ek'"}, {0x0536, 0x0539, "ZT'"}, {0x0536, 0x0549, "ZC'"},
    {0x0536, 0x0551, "ZC'"}, {0x0536, 0x0553, "ZP'"}, {0x0536, 0x0554, "ZK'"}, {0x0536, 0x0569, "Zt'"},
    {0x0536, 0x0579, "Zc'"}, {0x0536, 0x0581, "Zc'"}, {0x0536, 0x0583, "Zp'"}, {0x0536, 0x0584, "Zk'"},
    {0x0537, 0x0539, "ET'"}, {0x0537, 0x0549, "EC'"}, {0x0537, 0x0551, "EC'"}, {0x0537, 0x0553, "EP'"},
    {0x0537, 0x0554, "EK'"}, {0x0537, 0x0569, "Et'"}, {0x0537, 0x0579, "Ec'"}, {0x0537, 0x0581, "Ec'"},
    {0x0537, 0x0583, "Ep'"}, {0x0537, 0x0584, "Ek'"}, {0x0539, 0x0531, "T'A"}, {0x0539, 0x0532, "T'B"},
    {0x0539, 0x0533, "T'G"}, {0x0539, 0x0534, "T'D"}, {0x0539, 0x0535, "T'E"}, {0x0539, 0x0536, "T'Z"},
    {0x0539, 0x0537, "T'E"}, {0x0539, 0x0539, "T'T'"}, {0x0539, 0x053A, "T'Z"}, {0x0539, 0x053B, "T'I"},
    {0x0539, 0x053C, "T'L"}, {0x0539, 0x053D, "T'X"}, {0x0539, 0x053E, "T'C"}, {0x0539, 0x053F, "T'K"},
    {0x0539, 0x0540, "T'H"}, {0x0539, 0x0541, "T'J"}, {0x0539, 0x0542, "T'G"}, {0x0539, 0x0543, "T'C"},
    {0x0539, 0x0544, "T'M"}, {0x0539, 0x0545, "T'Y"}, {0x0539, 0x0546, "T'N"}, {0x0539, 0x0547, "T'S"},
    {0x0539, 0x0548, "T'O"}, {0x0539, 0x0549, "T'C'"}, {0x0539, 0x054A, "T'P"}, {0x0539, 0x054B, "T'J"},
    {0x0539, 0x054C, "T'R"}, {0x0539, 0x054D, "T'S"}, {0x0539, 0x054E, "T'V"}, {0x0539, 0x054F, "T'T"},
    {0x0539, 0x0550, "T'R"}, {0x0539, 0x0551, "T'C'"}, {0x0539, 0x0552, "T'W"}, {0x0539, 0x0553, "T'P'"},
    {0x0539, 0x0554, "T'K'"}, {0x0539, 0x0555, "T'O"}, {0x0539, 0x0556, "T'F"}, {0x0539, 0x0561, "T'a"},
    {0x0539, 0x0562, "T'b"}, {0x0539, 0x0563, "T'g"}, {0x0539, 0x0564, "T'd"}, {0x0539, 0x0565, "T'e"},
    {0x0539, 0x0566, "T'z"}, {0x0539, 0x0567, "T'e"}, {0x0539, 0x0569, "T't'"}, {0x0539, 0x056A, "T'z"},
    {0x0539, 0x056B, "T'i"}, {0x0539, 0x056C, "T'l"}, {0x0539, 0x056D, "T'x"}, {0x0539, 0x056E, "T'c"},
    {0x0539, 0x056F, "T'k"}, {0x0539, 0x0570, "T'h"}, {0x0539, 0x0571, "T'j"}, {0x0539, 0x0572, "T'g"},
    {0x0539, 0x0573, "T'c"}, {0x0539, 0x0574, "T'm"}, {0x0539, 0x0575, "T'y"}, {0x0539, 0x0576, "T'n"},
    {0x0539, 0x0577, "T's"}, {0x0539, 0x0578, "T'o"}, {0x0539, 0x0579, "T'c'"}, {0x0539, 0x057A, "T'p"},
    {0x0539, 0x057B, "T'j"}, {0x0539, 0x057C, "T'r"}, {0x0539, 0x057D, "T's"}, {0x0539, 0x057E, "T'v"},
    {0x0539, 0x057F, "T't"}, {0x0539, 0x0580, "T'r"}, {0x0539, 0x0581, "T'c'"}, {0x0539, 0x0582, "T'w"},
    {0x0539, 0x0583, "T'p'"}, {0x0539, 0x0584, "T'k'"}, {0x0539, 0x0585, "T'o"}, {0x0539, 0x0586, "T'f"},
    {0x0539, 0x0587, "T'ev"}, {0x053A, 0x0539, "ZT'"}, {0x053A, 0x0549, "ZC'"}, {0x053A, 0x0551, "ZC'"},
    {0x053A, 0x0553, "ZP'"}, {0x053A, 0x0554, "ZK'"}, {0x053A, 0x0569, "Zt'"}, {0x053A, 0x0579, "Zc'"},
    {0x053A, 0x0581, "Zc'"}, {0x053A, 0x0583, "Zp'"}, {0x053A, 0x0584, "Zk'"}, {0x053B, 0x0539, "IT'"},
    {0x053B, 0x0549, "IC'"}, {0x053B, 0x0551, "IC'"}, {0x053B, 0x0553, "IP'"}, {0x053B, 0x0554, "IK'"},
    {0x053B, 0x0569, "It'"}, {0x053B, 0x0579, "Ic'"}, {0x053B, 0x0581, "Ic'"}, {0x053B, 0x0583, "Ip'"},
    {0x053B, 0x0584, "Ik'"}, {0x053C, 0x0539, "LT'"}, {0x053C, 0x0549, "LC'"}, {0x053C, 0x0551, "LC'"},
    {0x053C, 0x0553, "LP'"}, {0x053C, 0x0554, "LK'"}, {0x053C, 0x0569, "Lt'"}, {0x053C, 0x0579, "Lc'"},
    {0x053C, 0x0581, "Lc'"}, {0x053C, 0x0583, "Lp'"}, {0x053C, 0x0584, "Lk'"}, {0x053D, 0x0539, "XT'"},
    {0x053D, 0x0549, "XC'"}, {0x053D, 0x0551, "XC'"}, {0x053D, 0x0553, "XP'"}, {0x053D, 0x0554, "XK'"},
    {0x053D, 0x0569, "Xt'"}, {0x053D, 0x0579, "Xc'"}, {0x053D, 0x0581, "Xc'"}, {0x053D, 0x0583, "Xp'"},
    {0x053D, 0x0584, "Xk'"}, {0x053E, 0x0539, "CT'"}, {0x053E, 0x0549, "CC'"}, {0x053E, 0x0551, "CC'"},
    {0x053E, 0x0553, "CP'"}, {0x053E, 0x0554, "CK'"}, {0x053E, 0x0569, "Ct'"}, {0x053E, 0x0579, "Cc'"},
    {0x053E, 0x0581, "Cc'"}, {0x053E, 0x0583, "Cp'"}, {0x053E, 0x0584, "Ck'"}, {0x053F, 0x0539, "KT'"},
    {0x053F, 0x0549, "KC'"}, {0x053F, 0x0551, "KC'"}, {0x053F, 0x0553, "KP'"}, {0x053F, 0x0554, "KK'"},
    {0x053F, 0x0569, "Kt'"}, {0x053F, 0x0579, "Kc'"}, {0x053F, 0x0581, "Kc'"}, {0x053F, 0x0583, "Kp'"},
    {0x053F, 0x0584, "Kk'"}, {0x0540, 0x0539, "HT'"}, {0x0540, 0x0549, "HC'"}, {0x0540, 0x0551, "HC'"},
    {0x0540, 0x0553, "HP'"}, {0x0540, 0x0554, "HK'"}, {0x0540, 0x0569, "Ht'"}, {0x0540, 0x0579, "Hc'"},
    {0x0540, 0x0581, "Hc'"}, {0x0540, 0x0583, "Hp'"}, {0x0540, 0x0584, "Hk'"}, {0x0541, 0x0539, "JT'"},
    {0x0541, 0x0549, "JC'"}, {0x0541, 0x0551, "JC'"}, {0x0541, 0x0553, "JP'"}, {0x0541, 0x0554, "JK'"},
    {0x0541, 0x0569, "Jt'"}, {0x0541, 0x0579, "Jc'"}, {0x0541, 0x0581, "Jc'"}, {0x0541, 0x0583, "Jp'"},
    {0x0541, 0x0584, "Jk'"}, {0x0542, 0x0539, "GT'"}, {0x0542, 0x0549, "GC'"}, {0x0542, 0x0551, "GC'"},
    {0x0542, 0x0553, "GP'"}, {0x0542, 0x0554, "GK'"}, {0x0542, 0x0569, "Gt'"}, {0x0542, 0x0579, "Gc'"},
    {0x0542, 0x0581, "Gc'"}, {0x0542, 0x0583, "Gp'"}, {0x0542, 0x0584, "Gk'"}, {0x0543, 0x0539, "CT'"},
    {0x0543, 0x0549, "CC'"}, {0x0543, 0x0551, "CC'"}, {0x0543, 0x0553, "CP'"}, {0x0543, 0x0554, "CK'"},
    {0x0543, 0x0569, "Ct'"}, {0x0543, 0x0579, "Cc'"}, {0x0543, 0x0581, "Cc'"}, {0x0543, 0x0583, "Cp'"},
    {0x0543, 0x0584, "Ck'"}, {0x0544, 0x0539, "MT'"}, {0x0544, 0x0549, "MC'"}, {0x0544, 0x0551, "MC'"},
    {0x0544, 0x0553, "MP'"}, {0x0544, 0x0554, "MK'"}, {0x0544, 0x0569, "Mt'"}, {0x0544, 0x0579, "Mc'"},
    {0x0544, 0x0581, "Mc'"}, {0x0544, 0x0583, "Mp'"}, {0x0544, 0x0584, "Mk'"}, {0x0545, 0x0539, "YT'"},
    {0x0545, 0x0549, "YC'"}, {0x0545, 0x0551, "YC'"}, {0x0545, 0x0553, "YP'"}, {0x0545, 0x0554, "YK'"},
    {0x0545, 0x0569, "Yt'"}, {0x0545, 0x0579, "Yc'"}, {0x0545, 0x0581, "Yc'"}, {0x0545, 0x0583, "Yp'"},
    {0x0545, 0x0584, "Yk'"}, {0x0546, 0x0539, "NT'"}, {0x0546, 0x0549, "NC'"}, {0x0546, 0x0551, "NC'"},
    {0x0546, 0x0553, "NP'"}, {0x0546, 0x0554, "NK'"}, {0x0546, 0x0569, "Nt'"}, {0x0546, 0x0579, "Nc'"},
    {0x0546, 0x0581, "Nc'"}, {0x0546, 0x0583, "Np'"}, {0x0546, 0x0584, "Nk'"}, {0x0547, 0x0539, "ST'"},
    {0x0547, 0x0549, "SC'"}, {0x0547, 0x0551, "SC'"}, {0x0547, 0x0553, "SP'"}, {0x0547, 0x0554, "SK'"},
    {0x0547, 0x0569, "St'"}, {0x0547, 0x0579, "Sc'"}, {0x0547, 0x0581, "Sc'"}, {0x0547, 0x0583, "Sp'"},
    {0x0547, 0x0584, "Sk'"}, {0x0548, 0x0539, "OT'"}, {0x0548, 0x0549, "OC'"}, {0x0548, 0x0551, "OC'"},
    {0x0548, 0x0552, "U"}, {0x0548, 0x0553, "OP'"}, {0x0548, 0x0554, "OK'"}, {0x0548, 0x0569, "Ot'"},
    {0x0548, 0x0579, "Oc'"}, {0x0548, 0x0581, "Oc'"}, {0x0548, 0x0583, "Op'"}, {0x0548, 0x0584, "Ok'"},
    {0x0549, 0x0531, "C'A"}, {0x0549, 0x0532, "C'B"}, {0x0549, 0x0533, "C'G"}, {0x0549, 0x0534, "C'D"},
    {0x0549, 0x0535, "C'E"}, {0x0549, 0x0536, "C'Z"}, {0x0549, 0x0537, "C'E"}, {0x0549, 0x0539, "C'T'"},
    {0x0549, 0x053A, "C'Z"}, {0x0549, 0x053B, "C'I"}, {0x0549, 0x053C, "C'L"}, {0x0549, 0x053D, "C'X"},
    {0x0549, 0x053E, "C'C"}, {0x0549, 0x053F, "C'K"}, {0x0549, 0x0540, "C'H"}, {0x0549, 0x0541, "C'J"},
    {0x0549, 0x0542, "C'G"}, {0x0549, 0x0543, "C'C"}, {0x0549, 0x0544, "C'M"}, {0x0549, 0x0545, "C'Y"},
    {0x0549, 0x0546, "C'N"}, {0x0549, 0x0547, "C'S"}, {0x0549, 0x0548, "C'O"}, {0x0549, 0x0549, "C'C'"},
    {0x0549, 0x054A, "C'P"}, {0x0549, 0x054B, "C'J"}, {0x0549, 0x054C, "C'R"}, {0x0549, 0x054D, "C'S"},
    {0x0549, 0x054E, "C'V"}, {0x0549, 0x054F, "C'T"}, {0x0549, 0x0550, "C'R"}, {0x0549, 0x0551, "C'C'"},
    {0x0549, 0x0552, "C'W"}, {0x0549, 0x0553, "C'P'"}, {0x0549, 0x0554, "C'K'"}, {0x0549, 0x0555, "C'O"},
    {0x0549, 0x0556, "C'F"}, {0x0549, 0x0561, "C'a"}, {0x0549, 0x0562, "C'b"}, {0x0549, 0x0563, "C'g"},
    {0x0549, 0x0564, "C'd"}, {0x0549, 0x0565, "C'e"}, {0x0549, 0x0566, "C'z"}, {0x0549, 0x0567, "C'e"},
    {0x0549, 0x0569, "C't'"}, {0x0549, 0x056A, "C'z"}, {0x0549, 0x056B, "C'i"}, {0x0549, 0x056C, "C'l"},
    {0x0549, 0x056D, "C'x"}, {0x0549, 0x056E, "C'c"}, {0x0549, 0x056F, "C'k"}, {0x0549, 0x0570, "C'h"},
    {0x0549, 0x0571, "C'j"}, {0x0549, 0x0572, "C'g"}, {0x0549, 0x0573, "C'c"}, {0x0549, 0x0574, "C'm"},
    {0x0549, 0x0575, "C'y"}, {0x0549, 0x0576, "C'n"}, {0x0549, 0x0577, "C's"}, {0x0549, 0x0578, "C'o"},
    {0x0549, 0x0579, "C'c'"}, {0x0549, 0x057A, "C'p"}, {0x0549, 0x057B, "C'j"}, {0x0549, 0x057C, "C'r"},
    {0x0549, 0x057D, "C's"}, {0x0549, 0x057E, "C'v"}, {0x0549, 0x057F, "C't"}, {0x0549, 0x0580, "C'r"},
    {0x0549, 0x0581, "C'c'"}, {0x0549, 0x0582, "C'w"}, {0x0549, 0x0583, "C'p'"}, {0x0549, 0x0584, "C'k'"},
    {0x0549, 0x0585, "C'o"}, {0x0549, 0x0586, "C'f"}, {0x0549, 0x0587, "C'ev"}, {0x054A, 0x0539, "PT'"},
    {0x054A, 0x0549, "PC'"}, {0x054A, 0x0551, "PC'"}, {0x054A, 0x0553, "PP'"}, {0x054A, 0x0554, "PK'"},
    {0x054A, 0x0569, "Pt'"}, {0x054A, 0x0579, "Pc'"}, {0x054A, 0x0581, "Pc'"}, {0x054A, 0x0583, "Pp'"},
    {0x054A, 0x0584, "Pk'"}, {0x054B, 0x0539, "JT'"}, {0x054B, 0x0549, "JC'"}, {0x054B, 0x0551, "JC'"},
    {0x054B, 0x0553, "JP'"}, {0x054B, 0x0554, "JK'"}, {0x054B, 0x0569, "Jt'"}, {0x054B, 0x0579, "Jc'"},
    {0x054B, 0x0581, "Jc'"}, {0x054B, 0x0583, "Jp'"}, {0x054B, 0x0584, "Jk'"}, {0x054C, 0x0539, "RT'"},
    {0x054C, 0x0549, "RC'"}, {0x054C, 0x0551, "RC'"}, {0x054C, 0x0553, "RP'"}, {0x054C, 0x0554, "RK'"},
    {0x054C, 0x0569, "Rt'"}, {0x054C, 0x0579, "Rc'"}, {0x054C, 0x0581, "Rc'"}, {0x054C, 0x0583, "Rp'"},
    {0x054C, 0x0584, "Rk'"}, {0x054D, 0x0539, "ST'"}, {0x054D, 0x0549, "SC'"}, {0x054D, 0x0551, "SC'"},
    {0x054D, 0x0553, "SP'"}, {0x054D, 0x0554, "SK'"}, {0x054D, 0x0569, "St'"}, {0x054D, 0x0579, "Sc'"},
    {0x054D, 0x0581, "Sc'"}, {0x054D, 0x0583, "Sp'"}, {0x054D, 0x0584, "Sk'"}, {0x054E, 0x0539, "VT'"},
    {0x054E, 0x0549, "VC'"}, {0x054E, 0x0551, "VC'"}, {0x054E, 0x0553, "VP'"}, {0x054E, 0x0554, "VK'"},
    {0x054E, 0x0569, "Vt'"}, {0x054E, 0x0579, "Vc'"}, {0x054E, 0x0581, "Vc'"}, {0x054E, 0x0583, "Vp'"},
    {0x054E, 0x0584, "Vk'"}, {0x054F, 0x0539, "TT'"}, {0x054F, 0x0549, "TC'"}, {0x054F, 0x0551, "TC'"},
    {0x054F, 0x0553, "TP'"}, {0x054F, 0x0554, "TK'"}, {0x054F, 0x0569, "Tt'"}, {0x054F, 0x0579, "Tc'"},
    {0x054F, 0x0581, "Tc'"}, {0x054F, 0x0583, "Tp'"}, {0x054F, 0x0584, "Tk'"}, {0x0550, 0x0539, "RT'"},
    {0x0550, 0x0549, "RC'"}, {0x0550, 0x0551, "RC'"}, {0x0550, 0x0553, "RP'"}, {0x0550, 0x0554, "RK'"},
    {0x0550, 0x0569, "Rt'"}, {0x0550, 0x0579, "Rc'"}, {0x0550, 0x0581, "Rc'"}, {0x0550, 0x0583, "Rp'"},
    {0x0550, 0x0584, "Rk'"}, {0x0551, 0x0531, "C'A"}, {0x0551, 0x0532, "C'B"}, {0x0551, 0x0533, "C'G"},
    {0x0551, 0x0534, "C'D"}, {0x0551, 0x0535, "C'E"}, {0x0551, 0x0536, "C'Z"}, {0x0551, 0x0537, "C'E"},
    {0x0551, 0x0539, "C'T'"}, {0x0551, 0x053A, "C'Z"}, {0x0551, 0x053B, "C'I"}, {0x0551, 0x053C, "C'L"},
    {0x0551, 0x053D, "C'X"}, {0x0551, 0x053E, "C'C"}, {0x0551, 0x053F, "C'K"}, {0x0551, 0x0540, "C'H"},
    {0x0551, 0x0541, "C'J"}, {0x0551, 0x0542, "C'G"}, {0x0551, 0x0543, "C'C"}, {0x0551, 0x0544, "C'M"},
    {0x0551, 0x0545, "C'Y"}, {0x0551, 0x0546, "C'N"}, {0x0551, 0x0547, "C'S"}, {0x0551, 0x0548, "C'O"},
    {0x0551, 0x0549, "C'C'"}, {0x0551, 0x054A, "C'P"}, {0x0551, 0x054B, "C'J"}, {0x0551, 0x054C, "C'R"},
    {0x0551, 0x054D, "C'S"}, {0x0551, 0x054E, "C'V"}, {0x0551, 0x054F, "C'T"}, {0x0551, 0x0550, "C'R"},
    {0x0551, 0x0551, "C'C'"}, {0x0551, 0x0552, "C'W"}, {0x0551, 0x0553, "C'P'"}, {0x0551, 0x0554, "C'K'"},
    {0x0551, 0x0555, "C'O"}, {0x0551, 0x0556, "C'F"}, {0x0551, 0x0561, "C'a"}, {0x0551, 0x0562, "C'b"},
    {0x0551, 0x0563, "C'g"}, {0x0551, 0x0564, "C'd"}, {0x0551, 0x0565, "C'e"}, {0x0551, 0x0566, "C'z"},
    {0x0551, 0x0567, "C'e"}, {0x0551, 0x0569, "C't'"}, {0x0551, 0x056A, "C'z"}, {0x0551, 0x056B, "C'i"},
    {0x0551, 0x056C, "C'l"}, {0x0551, 0x056D, "C'x"}, {0x0551, 0x056E, "C'c"}, {0x0551, 0x056F, "C'k"},
    {0x0551, 0x0570, "C'h"}, {0x0551, 0x0571, "C'j"}, {0x0551, 0x0572, "C'g"}, {0x0551, 0x0573, "C'c"},
    {0x0551, 0x0574, "C'm"}, {0x0551, 0x0575, "C'y"}, {0x0551, 0x0576, "C'n"}, {0x0551, 0x0577, "C's"},
    {0x0551, 0x0578, "C'o"}, {0x0551, 0x0579, "C'c'"}, {0x0551, 0x057A, "C'p"}, {0x0551, 0x057B, "C'j"},
    {0x0551, 0x057C, "C'r"}, {0x0551, 0x057D, "C's"}, {0x0551, 0x057E, "C'v"}, {0x0551, 0x057F, "C't"},
    {0x0551, 0x0580, "C'r"}, {0x0551, 0x0581, "C'c'"}, {0x0551, 0x0582, "C'w"}, {0x0551, 0x0583, "C'p'"},
    {0x0551, 0x0584, "C'k'"}, {0x0551, 0x0585, "C'o"}, {0x0551, 0x0586, "C'f"}, {0x0551, 0x0587, "C'ev"},
    {0x0552, 0x0539, "WT'"}, {0x0552, 0x0549, "WC'"}, {0x0552, 0x0551, "WC'"}, {0x0552, 0x0553, "WP'"},
    {0x0552, 0x0554, "WK'"}, {0x0552, 0x0569, "Wt'"}, {0x0552, 0x0579, "Wc'"}, {0x0552, 0x0581, "Wc'"},
    {0x0552, 0x0583, "Wp'"}, {0x0552, 0x0584, "Wk'"}, {0x0553, 0x0531, "P'A"}, {0x0553, 0x0532, "P'B"},
    {0x0553, 0x0533, "P'G"}, {0x0553, 0x0534, "P'D"}, {0x0553, 0x0535, "P'E"}, {0x0553, 0x0536, "P'Z"},
    {0x0553, 0x0537, "P'E"}, {0x0553, 0x0539, "P'T'"}, {0x0553, 0x053A, "P'Z"}, {0x0553, 0x053B, "P'I"},
    {0x0553, 0x053C, "P'L"}, {0x0553, 0x053D, "P'X"}, {0x0553, 0x053E, "P'C"}, {0x0553, 0x053F, "P'K"},
    {0x0553, 0x0540, "P'H"}, {0x0553, 0x0541, "P'J"}, {0x0553, 0x0542, "P'G"}, {0x0553, 0x0543, "P'C"},
    {0x0553, 0x0544, "P'M"}, {0x0553, 0x0545, "P'Y"}, {0x0553, 0x0546, "P'N"}, {0x0553, 0x0547, "P'S"},
    {0x0553, 0x0548, "P'O"}, {0x0553, 0x0549, "P'C'"}, {0x0553, 0x054A, "P'P"}, {0x0553, 0x054B, "P'J"},
    {0x0553, 0x054C, "P'R"}, {0x0553, 0x054D, "P'S"}, {0x0553, 0x054E, "P'V"}, {0x0553, 0x054F, "P'T"},
    {0x0553, 0x0550, "P'R"}, {0x0553, 0x0551, "P'C'"}, {0x0553, 0x0552, "P'W"}, {0x0553, 0x0553, "P'P'"},
    {0x0553, 0x0554, "P'K'"}, {0x0553, 0x0555, "P'O"}, {0x0553, 0x0556, "P'F"}, {0x0553, 0x0561, "P'a"},
    {0x0553, 0x0562, "P'b"}, {0x0553, 0x0563, "P'g"}, {0x0553, 0x0564, "P'd"}, {0x0553, 0x0565, "P'e"},
    {0x0553, 0x0566, "P'z"}, {0x0553, 0x0567, "P'e"}, {0x0553, 0x0569, "P't'"}, {0x0553, 0x056A, "P'z"},
    {0x0553, 0x056B, "P'i"}, {0x0553, 0x056C, "P'l"}, {0x0553, 0x056D, "P'x"}, {0x0553, 0x056E, "P'c"},
    {0x0553, 0x056F, "P'k"}, {0x0553, 0x0570, "P'h"}, {0x0553, 0x0571, "P'j"}, {0x0553, 0x0572, "P'g"},
    {0x0553, 0x0573, "P'c"}, {0x0553, 0x0574, "P'm"}, {0x0553, 0x0575, "P'y"}, {0x0553, 0x0576, "P'n"},
    {0x0553, 0x0577, "P's"}, {0x0553, 0x0578, "P'o"}, {0x0553, 0x0579, "P'c'"}, {0x0553, 0x057A, "P'p"},
    {0x0553, 0x057B, "P'j"}, {0x0553, 0x057C, "P'r"}, {0x0553, 0x057D, "P's"}, {0x0553, 0x057E, "P'v"},
    {0x0553, 0x057F, "P't"}, {0x0553, 0x0580, "P'r"}, {0x0553, 0x0581, "P'c'"}, {0x0553, 0x0582, "P'w"},
    {0x0553, 0x0583, "P'p'"}, {0x0553, 0x0584, "P'k'"}, {0x0553, 0x0585, "P'o"}, {0x0553, 0x0586, "P'f"},
    {0x0553, 0x0587, "P'ev"}, {0x0554, 0x0531, "K'A"}, {0x0554, 0x0532, "K'B"}, {0x0554, 0x0533, "K'G"},
    {0x0554, 0x0534, "K'D"}, {0x0554, 0x0535, "K'E"}, {0x0554, 0x0536, "K'Z"}, {0x0554, 0x0537, "K'E"},
    {0x0554, 0x0539, "K'T'"}, {0x0554, 0x053A, "K'Z"}, {0x0554, 0x053B, "K'I"}, {0x0554, 0x053C, "K'L"},
    {0x0554, 0x053D, "K'X"}, {0x0554, 0x053E, "K'C"}, {0x0554, 0x053F, "K'K"}, {0x0554, 0x0540, "K'H"},
    {0x0554, 0x0541, "K'J"}, {0x0554, 0x0542, "K'G"}, {0x0554, 0x0543, "K'C"}, {0x0554, 0x0544, "K'M"},
    {0x0554, 0x0545, "K'Y"}, {0x0554, 0x0546, "K'N"}, {0x0554, 0x0547, "K'S"}, {0x0554, 0x0548, "K'O"},
    {0x0554, 0x0549, "K'C'"}, {0x0554, 0x054A, "K'P"}, {0x0554, 0x054B, "K'J"}, {0x0554, 0x054C, "K'R"},
    {0x0554, 0x054D, "K'S"}, {0x0554, 0x054E, "K'V"}, {0x0554, 0x054F, "K'T"}, {0x0554, 0x0550, "K'R"},
    {0x0554, 0x0551, "K'C'"}, {0x0554, 0x0552, "K'W"}, {0x0554, 0x0553, "K'P'"}, {0x0554, 0x0554, "K'K'"},
    {0x0554, 0x0555, "K'O"}, {0x0554, 0x0556, "K'F"}, {0x0554, 0x0561, "K'a"}, {0x0554, 0x0562, "K'b"},
    {0x0554, 0x0563, "K'g"}, {0x0554, 0x0564, "K'd"}, {0x0554, 0x0565, "K'e"}, {0x0554, 0x0566, "K'z"},
    {0x0554, 0x0567, "K'e"}, {0x0554, 0x0569, "K't'"}, {0x0554, 0x056A, "K'z"}, {0x0554, 0x056B, "K'i"},
    {0x0554, 0x056C, "K'l"}, {0x0554, 0x056D, "K'x"}, {0x0554, 0x056E, "K'c"}, {0x0554, 0x056F, "K'k"},
    {0x0554, 0x0570, "K'h"}, {0x0554, 0x0571, "K'j"}, {0x0554, 0x0572, "K'g"}, {0x0554, 0x0573, "K'c"},
    {0x0554, 0x0574, "K'm"}, {0x0554, 0x0575, "K'y"}, {0x0554, 0x0576, "K'n"}, {0x0554, 0x0577, "K's"},
    {0x0554, 0x0578, "K'o"}, {0x0554, 0x0579, "K'c'"}, {0x0554, 0x057A, "K'p"}, {0x0554, 0x057B, "K'j"},
    {0x0554, 0x057C, "K'r"}, {0x0554, 0x057D, "K's"}, {0x0554, 0x057E, "K'v"}, {0x0554, 0x057F, "K't"},
    {0x0554, 0x0580, "K'r"}, {0x0554, 0x0581, "K'c'"}, {0x0554, 0x0582, "K'w"}, {0x0554, 0x0583, "K'p'"},
    {0x0554, 0x0584, "K'k'"}, {0x0554, 0x0585, "K'o"}, {0x0554, 0x0586, "K'f"}, {0x0554, 0x0587, "K'ev"},
    {0x0555, 0x0539, "OT'"}, {0x0555, 0x0549, "OC'"}, {0x0555, 0x0551, "OC'"}, {0x0555, 0x0553, "OP'"},
    {0x0555, 0x0554, "OK'"}, {0x0555, 0x0569, "Ot'"}, {0x0555, 0x0579, "Oc'"}, {0x0555, 0x0581, "Oc'"},
    {0x0555, 0x0583, "Op'"}, {0x0555, 0x0584, "Ok'"}, {0x0556, 0x0539, "FT'"}, {0x0556, 0x0549, "FC'"},
    {0x0556, 0x0551, "FC'"}, {0x0556, 0x0553, "FP'"}, {0x0556, 0x0554, "FK'"}, {0x0556, 0x0569, "Ft'"},
    {0x0556, 0x0579, "Fc'"}, {0x0556, 0x0581, "Fc'"}, {0x0556, 0x0583, "Fp'"}, {0x0556, 0x0584, "Fk'"},
    {0x0561, 0x0539, "aT'"}, {0x0561, 0x0549, "aC'"}, {0x0561, 0x0551, "aC'"}, {0x0561, 0x0553, "aP'"},
    {0x0561, 0x0554, "aK'"}, {0x0561, 0x0569, "at'"}, {0x0561, 0x0579, "ac'"}, {0x0561, 0x0581, "ac'"},
    {0x0561, 0x0583, "ap'"}, {0x0561, 0x0584, "ak'"}, {0x0562, 0x0539, "bT'"}, {0x0562, 0x0549, "bC'"},
    {0x0562, 0x0551, "bC'"}, {0x0562, 0x0553, "bP'"}, {0x0562, 0x0554, "bK'"}, {0x0562, 0x0569, "bt'"},
    {0x0562, 0x0579, "bc'"}, {0x0562, 0x0581, "bc'"}, {0x0562, 0x0583, "bp'"}, {0x0562, 0x0584, "bk'"},
    {0x0563, 0x0539, "gT'"}, {0x0563, 0x0549, "gC'"}, {0x0563, 0x0551, "gC'"}, {0x0563, 0x0553, "gP'"},
    {0x0563, 0x0554, "gK'"}, {0x0563, 0x0569, "gt'"}, {0x0563, 0x0579, "gc'"}, {0x0563, 0x0581, "gc'"},
    {0x0563, 0x0583, "gp'"}, {0x0563, 0x0584, "gk'"}, {0x0564, 0x0539, "dT'"}, {0x0564, 0x0549, "dC'"},
    {0x0564, 0x0551, "dC'"}, {0x0564, 0x0553, "dP'"}, {0x0564, 0x0554, "dK'"}, {0x0564, 0x0569, "dt'"},
    {0x0564, 0x0579, "dc'"}, {0x0564, 0x0581, "dc'"}, {0x0564, 0x0583, "dp'"}, {0x0564, 0x0584, "dk'"},
    {0x0565, 0x0539, "eT'"}, {0x0565, 0x0549, "eC'"}, {0x0565, 0x0551, "eC'"}, {0x0565, 0x0553, "eP'"},
    {0x0565, 0x0554, "eK'"}, {0x0565, 0x0569, "et'"}, {0x0565, 0x0579, "ec'"}, {0x0565, 0x0581, "ec'"},
    {0x0565, 0x0583, "ep'"}, {0x0565, 0x0584, "ek'"}, {0x0566, 0x0539, "zT'"}, {0x0566, 0x0549, "zC'"},
    {0x0566, 0x0551, "zC'"}, {0x0566, 0x0553, "zP'"}, {0x0566, 0x0554, "zK'"}, {0x0566, 0x0569, "zt'"},
    {0x0566, 0x0579, "zc'"}, {0x0566, 0x0581, "zc'"}, {0x0566, 0x0583, "zp'"}, {0x0566, 0x0584, "zk'"},
    {0x0567, 0x0539, "eT'"}, {0x0567, 0x0549, "eC'"}, {0x0567, 0x0551, "eC'"}, {0x0567, 0x0553, "eP'"},
    {0x0567, 0x0554, "eK'"}, {0x0567, 0x0569, "et'"}, {0x0567, 0x0579, "ec'"}, {0x0567, 0x0581, "ec'"},
    {0x0567, 0x0583, "ep'"}, {0x0567, 0x0584, "ek'"}, {0x0569, 0x0531, "t'A"}, {0x0569, 0x0532, "t'B"},
    {0x0569, 0x0533, "t'G"}, {0x0569, 0x0534, "t'D"}, {0x0569, 0x0535, "t'E"}, {0x0569, 0x0536, "t'Z"},
    {0x0569, 0x0537, "t'E"}, {0x0569, 0x0539, "t'T'"}, {0x0569, 0x053A, "t'Z"}, {0x0569, 0x053B, "t'I"},
    {0x0569, 0x053C, "t'L"}, {0x0569, 0x053D, "t'X"}, {0x0569, 0x053E, "t'C"}, {0x0569, 0x053F, "t'K"},
    {0x0569, 0x0540, "t'H"}, {0x0569, 0x0541, "t'J"}, {0x0569, 0x0542, "t'G"}, {0x0569, 0x0543, "t'C"},
    {0x0569, 0x0544, "t'M"}, {0x0569, 0x0545, "t'Y"}, {0x0569, 0x0546, "t'N"}, {0x0569, 0x0547, "t'S"},
    {0x0569, 0x0548, "t'O"}, {0x0569, 0x0549, "t'C'"}, {0x0569, 0x054A, "t'P"}, {0x0569, 0x054B, "t'J"},
    {0x0569, 0x054C, "t'R"}, {0x0569, 0x054D, "t'S"}, {0x0569, 0x054E, "t'V"}, {0x0569, 0x054F, "t'T"},
    {0x0569, 0x0550, "t'R"}, {0x0569, 0x0551, "t'C'"}, {0x0569, 0x0552, "t'W"}, {0x0569, 0x0553, "t'P'"},
    {0x0569, 0x0554, "t'K'"}, {0x0569, 0x0555, "t'O"}, {0x0569, 0x0556, "t'F"}, {0x0569, 0x0561, "t'a"},
    {0x0569, 0x0562, "t'b"}, {0x0569, 0x0563, "t'g"}, {0x0569, 0x0564, "t'd"}, {0x0569, 0x0565, "t'e"},
    {0x0569, 0x0566, "t'z"}, {0x0569, 0x0567, "t'e"}, {0x0569, 0x0569, "t't'"}, {0x0569, 0x056A, "t'z"},
    {0x0569, 0x056B, "t'i"}, {0x0569, 0x056C, "t'l"}, {0x0569, 0x056D, "t'x"}, {0x0569, 0x056E, "t'c"},
    {0x0569, 0x056F, "t'k"}, {0x0569, 0x0570, "t'h"}, {0x0569, 0x0571, "t'j"}, {0x0569, 0x0572, "t'g"},
    {0x0569, 0x0573, "t'c"}, {0x0569, 0x0574, "t'm"}, {0x0569, 0x0575, "t'y"}, {0x0569, 0x0576, "t'n"},
    {0x0569, 0x0577, "t's"}, {0x0569, 0x0578, "t'o"}, {0x0569, 0x0579, "t'c'"}, {0x0569, 0x057A, "t'p"},
    {0x0569, 0x057B, "t'j"}, {0x0569, 0x057C, "t'r"}, {0x0569, 0x057D, "t's"}, {0x0569, 0x057E, "t'v"},
    {0x0569, 0x057F, "t't"}, {0x0569, 0x0580, "t'r"}, {0x0569, 0x0581, "t'c'"}, {0x0569, 0x0582, "t'w"},
    {0x0569, 0x0583, "t'p'"}, {0x0569, 0x0584, "t'k'"}, {0x0569, 0x0585, "t'o"}, {0x0569, 0x0586, "t'f"},
    {0x0569, 0x0587, "t'ev"}, {0x056A, 0x0539, "zT'"}, {0x056A, 0x0549, "zC'"}, {0x056A, 0x0551, "zC'"},
    {0x056A, 0x0553, "zP'"}, {0x056A, 0x0554, "zK'"}, {0x056A, 0x0569, "zt'"}, {0x056A, 0x0579, "zc'"},
    {0x056A, 0x0581, "zc'"}, {0x056A, 0x0583, "zp'"}, {0x056A, 0x0584, "zk'"}, {0x056B, 0x0539, "iT'"},
    {0x056B, 0x0549, "iC'"}, {0x056B, 0x0551, "iC'"}, {0x056B, 0x0553, "iP'"}, {0x056B, 0x0554, "iK'"},
    {0x056B, 0x0569, "it'"}, {0x056B, 0x0579, "ic'"}, {0x056B, 0x0581, "ic'"}, {0x056B, 0x0583, "ip'"},
    {0x056B, 0x0584, "ik'"}, {0x056C, 0x0539, "lT'"}, {0x056C, 0x0549, "lC'"}, {0x056C, 0x0551, "lC'"},
    {0x056C, 0x0553, "lP'"}, {0x056C, 0x0554, "lK'"}, {0x056C, 0x0569, "lt'"}, {0x056C, 0x0579, "lc'"},
    {0x056C, 0x0581, "lc'"}, {0x056C, 0x0583, "lp'"}, {0x056C, 0x0584, "lk'"}, {0x056D, 0x0539, "xT'"},
    {0x056D, 0x0549, "xC'"}, {0x056D, 0x0551, "xC'"}, {0x056D, 0x0553, "xP'"}, {0x056D, 0x0554, "xK'"},
    {0x056D, 0x0569, "xt'"}, {0x056D, 0x0579, "xc'"}, {0x056D, 0x0581, "xc'"}, {0x056D, 0x0583, "xp'"},
    {0x056D, 0x0584, "xk'"}, {0x056E, 0x0539, "cT'"}, {0x056E, 0x0549, "cC'"}, {0x056E, 0x0551, "cC'"},
    {0x056E, 0x0553, "cP'"}, {0x056E, 0x0554, "cK'"}, {0x056E, 0x0569, "ct'"}, {0x056E, 0x0579, "cc'"},
    {0x056E, 0x0581, "cc'"}, {0x056E, 0x0583, "cp'"}, {0x056E, 0x0584, "ck'"}, {0x056F, 0x0539, "kT'"},
    {0x056F, 0x0549, "kC'"}, {0x056F, 0x0551, "kC'"}, {0x056F, 0x0553, "kP'"}, {0x056F, 0x0554, "kK'"},
    {0x056F, 0x0569, "kt'"}, {0x056F, 0x0579, "kc'"}, {0x056F, 0x0581, "kc'"}, {0x056F, 0x0583, "kp'"},
    {0x056F, 0x0584, "kk'"}, {0x0570, 0x0539, "hT'"}, {0x0570, 0x0549, "hC'"}, {0x0570, 0x0551, "hC'"},
    {0x0570, 0x0553, "hP'"}, {0x0570, 0x0554, "hK'"}, {0x0570, 0x0569, "ht'"}, {0x0570, 0x0579, "hc'"},
    {0x0570, 0x0581, "hc'"}, {0x0570, 0x0583, "hp'"}, {0x0570, 0x0584, "hk'"}, {0x0571, 0x0539, "jT'"},
    {0x0571, 0x0549, "jC'"}, {0x0571, 0x0551, "jC'"}, {0x0571, 0x0553, "jP'"}, {0x0571, 0x0554, "jK'"},
    {0x0571, 0x0569, "jt'"}, {0x0571, 0x0579, "jc'"}, {0x0571, 0x0581, "jc'"}, {0x0571, 0x0583, "jp'"},
    {0x0571, 0x0584, "jk'"}, {0x0572, 0x0539, "gT'"}, {0x0572, 0x0549, "gC'"}, {0x0572, 0x0551, "gC'"},
    {0x0572, 0x0553, "gP'"}, {0x0572, 0x0554, "gK'"}, {0x0572, 0x0569, "gt'"}, {0x0572, 0x0579, "gc'"},
    {0x0572, 0x0581, "gc'"}, {0x0572, 0x0583, "gp'"}, {0x0572, 0x0584, "gk'"}, {0x0573, 0x0539, "cT'"},
    {0x0573, 0x0549, "cC'"}, {0x0573, 0x0551, "cC'"}, {0x0573, 0x0553, "cP'"}, {0x0573, 0x0554, "cK'"},
    {0x0573, 0x0569, "ct'"}, {0x0573, 0x0579, "cc'"}, {0x0573, 0x0581, "cc'"}, {0x0573, 0x0583, "cp'"},
    {0x0573, 0x0584, "ck'"}, {0x0574, 0x0539, "mT'"}, {0x0574, 0x0549, "mC'"}, {0x0574, 0x0551, "mC'"},
    {0x0574, 0x0553, "mP'"}, {0x0574, 0x0554, "mK'"}, {0x0574, 0x0569, "mt'"}, {0x0574, 0x0579, "mc'"},
    {0x0574, 0x0581, "mc'"}, {0x0574, 0x0583, "mp'"}, {0x0574, 0x0584, "mk'"}, {0x0575, 0x0539, "yT'"},
    {0x0575, 0x0549, "yC'"}, {0x0575, 0x0551, "yC'"}, {0x0575, 0x0553, "yP'"}, {0x0575, 0x0554, "yK'"},
    {0x0575, 0x0569, "yt'"}, {0x0575, 0x0579, "yc'"}, {0x0575, 0x0581, "yc'"}, {0x0575, 0x0583, "yp'"},
    {0x0575, 0x0584, "yk'"}, {0x0576, 0x0539, "nT'"}, {0x0576, 0x0549, "nC'"}, {0x0576, 0x0551, "nC'"},
    {0x0576, 0x0553, "nP'"}, {0x0576, 0x0554, "nK'"}, {0x0576, 0x0569, "nt'"}, {0x0576, 0x0579, "nc'"},
    {0x0576, 0x0581, "nc'"}, {0x0576, 0x0583, "np'"}, {0x0576, 0x0584, "nk'"}, {0x0577, 0x0539, "sT'"},
    {0x0577, 0x0549, "sC'"}, {0x0577, 0x0551, "sC'"}, {0x0577, 0x0553, "sP'"}, {0x0577, 0x0554, "sK'"},
    {0x0577, 0x0569, "st'"}, {0x0577, 0x0579, "sc'"}, {0x0577, 0x0581, "sc'"}, {0x0577, 0x0583, "sp'"},
    {0x0577, 0x0584, "sk'"}, {0x0578, 0x0539, "oT'"}, {0x0578, 0x0549, "oC'"}, {0x0578, 0x0551, "oC'"},
    {0x0578, 0x0553, "oP'"}, {0x0578, 0x0554, "oK'"}, {0x0578, 0x0569, "ot'"}, {0x0578, 0x0579, "oc'"},
    {0x0578, 0x0581, "oc'"}, {0x0578, 0x0582, "u"}, {0x0578, 0x0583, "op'"}, {0x0578, 0x0584, "ok'"},
    {0x0579, 0x0531, "c'A"}, {0x0579, 0x0532, "c'B"}, {0x0579, 0x0533, "c'G"}, {0x0579, 0x0534, "c'D"},
    {0x0579, 0x0535, "c'E"}, {0x0579, 0x0536, "c'Z"}, {0x0579, 0x0537, "c'E"}, {0x0579, 0x0539, "c'T'"},
    {0x0579, 0x053A, "c'Z"}, {0x0579, 0x053B, "c'I"}, {0x0579, 0x053C, "c'L"}, {0x0579, 0x053D, "c'X"},
    {0x0579, 0x053E, "c'C"}, {0x0579, 0x053F, "c'K"}, {0x0579, 0x0540, "c'H"}, {0x0579, 0x0541, "c'J"},
    {0x0579, 0x0542, "c'G"}, {0x0579, 0x0543, "c'C"}, {0x0579, 0x0544, "c'M"}, {0x0579, 0x0545, "c'Y"},
    {0x0579, 0x0546, "c'N"}, {0x0579, 0x0547, "c'S"}, {0x0579, 0x0548, "c'O"}, {0x0579, 0x0549, "c'C'"},
    {0x0579, 0x054A, "c'P"}, {0x0579, 0x054B, "c'J"}, {0x0579, 0x054C, "c'R"}, {0x0579, 0x054D, "c'S"},
    {0x0579, 0x054E, "c'V"}, {0x0579, 0x054F, "c'T"}, {0x0579, 0x0550, "c'R"}, {0x0579, 0x0551, "c'C'"},
    {0x0579, 0x0552, "c'W"}, {0x0579, 0x0553, "c'P'"}, {0x0579, 0x0554, "c'K'"}, {0x0579, 0x0555, "c'O"},
    {0x0579, 0x0556, "c'F"}, {0x0579, 0x0561, "c'a"}, {0x0579, 0x0562, "c'b"}, {0x0579, 0x0563, "c'g"},
    {0x0579, 0x0564, "c'd"}, {0x0579, 0x0565, "c'e"}, {0x0579, 0x0566, "c'z"}, {0x0579, 0x0567, "c'e"},
    {0x0579, 0x0569, "c't'"}, {0x0579, 0x056A, "c'z"}, {0x0579, 0x056B, "c'i"}, {0x0579, 0x056C, "c'l"},
    {0x0579, 0x056D, "c'x"}, {0x0579, 0x056E, "c'c"}, {0x0579, 0x056F, "c'k"}, {0x0579, 0x0570, "c'h"},
    {0x0579, 0x0571, "c'j"}, {0x0579, 0x0572, "c'g"}, {0x0579, 0x0573, "c'c"}, {0x0579, 0x0574, "c'm"},
    {0x0579, 0x0575, "c'y"}, {0x0579, 0x0576, "c'n"}, {0x0579, 0x0577, "c's"}, {0x0579, 0x0578, "c'o"},
    {0x0579, 0x0579, "c'c'"}, {0x0579, 0x057A, "c'p"}, {0x0579, 0x057B, "c'j"}, {0x0579, 0x057C, "c'r"},
    {0x0579, 0x057D, "c's"}, {0x0579, 0x057E, "c'v"}, {0x0579, 0x057F, "c't"}, {0x0579, 0x0580, "c'r"},
    {0x0579, 0x0581, "c'c'"}, {0x0579, 0x0582, "c'w"}, {0x0579, 0x0583, "c'p'"}, {0x0579, 0x0584, "c'k'"},
    {0x0579, 0x0585, "c'o"}, {0x0579, 0x0586, "c'f"}, {0x0579, 0x0587, "c'ev"}, {0x057A, 0x0539, "pT'"},
    {0x057A, 0x0549, "pC'"}, {0x057A, 0x0551, "pC'"}, {0x057A, 0x0553, "pP'"}, {0x057A, 0x0554, "pK'"},
    {0x057A, 0x0569, "pt'"}, {0x057A, 0x0579, "pc'"}, {0x057A, 0x0581, "pc'"}, {0x057A, 0x0583, "pp'"},
    {0x057A, 0x0584, "pk'"}, {0x057B, 0x0539, "jT'"}, {0x057B, 0x0549, "jC'"}, {0x057B, 0x0551, "jC'"},
    {0x057B, 0x0553, "jP'"}, {0x057B, 0x0554, "jK'"}, {0x057B, 0x0569, "jt'"}, {0x057B, 0x0579, "jc'"},
    {0x057B, 0x0581, "jc'"}, {0x057B, 0x0583, "jp'"}, {0x057B, 0x0584, "jk'"}, {0x057C, 0x0539, "rT'"},
    {0x057C, 0x0549, "rC'"}, {0x057C, 0x0551, "rC'"}, {0x057C, 0x0553, "rP'"}, {0x057C, 0x0554, "rK'"},
    {0x057C, 0x0569, "rt'"}, {0x057C, 0x0579, "rc'"}, {0x057C, 0x0581, "rc'"}, {0x057C, 0x0583, "rp'"},
    {0x057C, 0x0584, "rk'"}, {0x057D, 0x0539, "sT'"}, {0x057D, 0x0549, "sC'"}, {0x057D, 0x0551, "sC'"},
    {0x057D, 0x0553, "sP'"}, {0x057D, 0x0554, "sK'"}, {0x057D, 0x0569, "st'"}, {0x057D, 0x0579, "sc'"},
    {0x057D, 0x0581, "sc'"}, {0x057D, 0x0583, "sp'"}, {0x057D, 0x0584, "sk'"}, {0x057E, 0x0539, "vT'"},
    {0x057E, 0x0549, "vC'"}, {0x057E, 0x0551, "vC'"}, {0x057E, 0x0553, "vP'"}, {0x057E, 0x0554, "vK'"},
    {0x057E, 0x0569, "vt'"}, {0x057E, 0x0579, "vc'"}, {0x057E, 0x0581, "vc'"}, {0x057E, 0x0583, "vp'"},
    {0x057E, 0x0584, "vk'"}, {0x057F, 0x0539, "tT'"}, {0x057F, 0x0549, "tC'"}, {0x057F, 0x0551, "tC'"},
    {0x057F, 0x0553, "tP'"}, {0x057F, 0x0554, "tK'"}, {0x057F, 0x0569, "tt'"}, {0x057F, 0x0579, "tc'"},
    {0x057F, 0x0581, "tc'"}, {0x057F, 0x0583, "tp'"}, {0x057F, 0x0584, "tk'"}, {0x0580, 0x0539, "rT'"},
    {0x0580, 0x0549, "rC'"}, {0x0580, 0x0551, "rC'"}, {0x0580, 0x0553, "rP'"}, {0x0580, 0x0554, "rK'"},
    {0x0580, 0x0569, "rt'"}, {0x0580, 0x0579, "rc'"}, {0x0580, 0x0581, "rc'"}, {0x0580, 0x0583, "rp'"},
    {0x0580, 0x0584, "rk'"}, {0x0581, 0x0531, "c'A"}, {0x0581, 0x0532, "c'B"}, {0x0581, 0x0533, "c'G"},
    {0x0581, 0x0534, "c'D"}, {0x0581, 0x0535, "c'E"}, {0x0581, 0x0536, "c'Z"}, {0x0581, 0x0537, "c'E"},
    {0x0581, 0x0539, "c'T'"}, {0x0581, 0x053A, "c'Z"}, {0x0581, 0x053B, "c'I"}, {0x0581, 0x053C, "c'L"},
    {0x0581, 0x053D, "c'X"}, {0x0581, 0x053E, "c'C"}, {0x0581, 0x053F, "c'K"}, {0x0581, 0x0540, "c'H"},
    {0x0581, 0x0541, "c'J"}, {0x0581, 0x0542, "c'G"}, {0x0581, 0x0543, "c'C"}, {0x0581, 0x0544, "c'M"},
    {0x0581, 0x0545, "c'Y"}, {0x0581, 0x0546, "c'N"}, {0x0581, 0x0547, "c'S"}, {0x0581, 0x0548, "c'O"},
    {0x0581, 0x0549, "c'C'"}, {0x0581, 0x054A, "c'P"}, {0x0581, 0x054B, "c'J"}, {0x0581, 0x054C, "c'R"},
    {0x0581, 0x054D, "c'S"}, {0x0581, 0x054E, "c'V"}, {0x0581, 0x054F, "c'T"}, {0x0581, 0x0550, "c'R"},
    {0x0581, 0x0551, "c'C'"}, {0x0581, 0x0552, "c'W"}, {0x0581, 0x0553, "c'P'"}, {0x0581, 0x0554, "c'K'"},
    {0x0581, 0x0555, "c'O"}, {0x0581, 0x0556, "c'F"}, {0x0581, 0x0561, "c'a"}, {0x0581, 0x0562, "c'b"},
    {0x0581, 0x0563, "c'g"}, {0x0581, 0x0564, "c'd"}, {0x0581, 0x0565, "c'e"}, {0x0581, 0x0566, "c'z"},
    {0x0581, 0x0567, "c'e"}, {0x0581, 0x0569, "c't'"}, {0x0581, 0x056A, "c'z"}, {0x0581, 0x056B, "c'i"},
    {0x0581, 0x056C, "c'l"}, {0x0581, 0x056D, "c'x"}, {0x0581, 0x056E, "c'c"}, {0x0581, 0x056F, "c'k"},
    {0x0581, 0x0570, "c'h"}, {0x0581, 0x0571, "c'j"}, {0x0581, 0x0572, "c'g"}, {0x0581, 0x0573, "c'c"},
    {0x0581, 0x0574, "c'm"}, {0x0581, 0x0575, "c'y"}, {0x0581, 0x0576, "c'n"}, {0x0581, 0x0577, "c's"},
    {0x0581, 0x0578, "c'o"}, {0x0581, 0x0579, "c'c'"}, {0x0581, 0x057A, "c'p"}, {0x0581, 0x057B, "c'j"},
    {0x0581, 0x057C, "c'r"}, {0x0581, 0x057D, "c's"}, {0x0581, 0x057E, "c'v"}, {0x0581, 0x057F, "c't"},
    {0x0581, 0x0580, "c'r"}, {0x0581, 0x0581, "c'c'"}, {0x0581, 0x0582, "c'w"}, {0x0581, 0x0583, "c'p'"},
    {0x0581, 0x0584, "c'k'"}, {0x0581, 0x0585, "c'o"}, {0x0581, 0x0586, "c'f"}, {0x0581, 0x0587, "c'ev"},
    {0x0582, 0x0539, "wT'"}, {0x0582, 0x0549, "wC'"}, {0x0582, 0x0551, "wC'"}, {0x0582, 0x0553, "wP'"},
    {0x0582, 0x0554, "wK'"}, {0x0582, 0x0569, "wt'"}, {0x0582, 0x0579, "wc'"}, {0x0582, 0x0581, "wc'"},
    {0x0582, 0x0583, "wp'"}, {0x0582, 0x0584, "wk'"}, {0x0583, 0x0531, "p'A"}, {0x0583, 0x0532, "p'B"},
    {0x0583, 0x0533, "p'G"}, {0x0583, 0x0534, "p'D"}, {0x0583, 0x0535, "p'E"}, {0x0583, 0x0536, "p'Z"},
    {0x0583, 0x0537, "p'E"}, {0x0583, 0x0539, "p'T'"}, {0x0583, 0x053A, "p'Z"}, {0x0583, 0x053B, "p'I"},
    {0x0583, 0x053C, "p'L"}, {0x0583, 0x053D, "p'X"}, {0x0583, 0x053E, "p'C"}, {0x0583, 0x053F, "p'K"},
    {0x0583, 0x0540, "p'H"}, {0x0583, 0x0541, "p'J"}, {0x0583, 0x0542, "p'G"}, {0x0583, 0x0543, "p'C"},
    {0x0583, 0x0544, "p'M"}, {0x0583, 0x0545, "p'Y"}, {0x0583, 0x0546, "p'N"}, {0x0583, 0x0547, "p'S"},
    {0x0583, 0x0548, "p'O"}, {0x0583, 0x0549, "p'C'"}, {0x0583, 0x054A, "p'P"}, {0x0583, 0x054B, "p'J"},
    {0x0583, 0x054C, "p'R"}, {0x0583, 0x054D, "p'S"}, {0x0583, 0x054E, "p'V"}, {0x0583, 0x054F, "p'T"},
    {0x0583, 0x0550, "p'R"}, {0x0583, 0x0551, "p'C'"}, {0x0583, 0x0552, "p'W"}, {0x0583, 0x0553, "p'P'"},
    {0x0583, 0x0554, "p'K'"}, {0x0583, 0x0555, "p'O"}, {0x0583, 0x0556, "p'F"}, {0x0583, 0x0561, "p'a"},
    {0x0583, 0x0562, "p'b"}, {0x0583, 0x0563, "p'g"}, {0x0583, 0x0564, "p'd"}, {0x0583, 0x0565, "p'e"},
    {0x0583, 0x0566, "p'z"}, {0x0583, 0x0567, "p'e"}, {0x0583, 0x0569, "p't'"}, {0x0583, 0x056A, "p'z"},
    {0x0583, 0x056B, "p'i"}, {0x0583, 0x056C, "p'l"}, {0x0583, 0x056D, "p'x"}, {0x0583, 0x056E, "p'c"},
    {0x0583, 0x056F, "p'k"}, {0x0583, 0x0570, "p'h"}, {0x0583, 0x0571, "p'j"}, {0x0583, 0x0572, "p'g"},
    {0x0583, 0x0573, "p'c"}, {0x0583, 0x0574, "p'm"}, {0x0583, 0x0575, "p'y"}, {0x0583, 0x0576, "p'n"},
    {0x0583, 0x0577, "p's"}, {0x0583, 0x0578, "p'o"}, {0x0583, 0x0579, "p'c'"}, {0x0583, 0x057A, "p'p"},
    {0x0583, 0x057B, "p'j"}, {0x0583, 0x057C, "p'r"}, {0x0583, 0x057D, "p's"}, {0x0583, 0x057E, "p'v"},
    {0x0583, 0x057F, "p't"}, {0x0583, 0x0580, "p'r"}, {0x0583, 0x0581, "p'c'"}, {0x0583, 0x0582, "p'w"},
    {0x0583, 0x0583, "p'p'"}, {0x0583, 0x0584, "p'k'"}, {0x0583, 0x0585, "p'o"}, {0x0583, 0x0586, "p'f"},
    {0x0583, 0x0587, "p'ev"}, {0x0584, 0x0531, "k'A"}, {0x0584, 0x0532, "k'B"}, {0x0584, 0x0533, "k'G"},
    {0x0584, 0x0534, "k'D"}, {0x0584, 0x0535, "k'E"}, {0x0584, 0x0536, "k'Z"}, {0x0584, 0x0537, "k'E"},
    {0x0584, 0x0539, "k'T'"}, {0x0584, 0x053A, "k'Z"}, {0x0584, 0x053B, "k'I"}, {0x0584, 0x053C, "k'L"},
    {0x0584, 0x053D, "k'X"}, {0x0584, 0x053E, "k'C"}, {0x0584, 0x053F, "k'K"}, {0x0584, 0x0540, "k'H"},
    {0x0584, 0x0541, "k'J"}, {0x0584, 0x0542, "k'G"}, {0x0584, 0x0543, "k'C"}, {0x0584, 0x0544, "k'M"},
    {0x0584, 0x0545, "k'Y"}, {0x0584, 0x0546, "k'N"}, {0x0584, 0x0547, "k'S"}, {0x0584, 0x0548, "k'O"},
    {0x0584, 0x0549, "k'C'"}, {0x0584, 0x054A, "k'P"}, {0x0584, 0x054B, "k'J"}, {0x0584, 0x054C, "k'R"},
    {0x0584, 0x054D, "k'S"}, {0x0584, 0x054E, "k'V"}, {0x0584, 0x054F, "k'T"}, {0x0584, 0x0550, "k'R"},
    {0x0584, 0x0551, "k'C'"}, {0x0584, 0x0552, "k'W"}, {0x0584, 0x0553, "k'P'"}, {0x0584, 0x0554, "k'K'"},
    {0x0584, 0x0555, "k'O"}, {0x0584, 0x0556, "k'F"}, {0x0584, 0x0561, "k'a"}, {0x0584, 0x0562, "k'b"},
    {0x0584, 0x0563, "k'g"}, {0x0584, 0x0564, "k'd"}, {0x0584, 0x0565, "k'e"}, {0x0584, 0x0566, "k'z"},
    {0x0584, 0x0567, "k'e"}, {0x0584, 0x0569, "k't'"}, {0x0584, 0x056A, "k'z"}, {0x0584, 0x056B, "k'i"},
    {0x0584, 0x056C, "k'l"}, {0x0584, 0x056D, "k'x"}, {0x0584, 0x056E, "k'c"}, {0x0584, 0x056F, "k'k"},
    {0x0584, 0x0570, "k'h"}, {0x0584, 0x0571, "k'j"}, {0x0584, 0x0572, "k'g"}, {0x0584, 0x0573, "k'c"},
    {0x0584, 0x0574, "k'm"}, {0x0584, 0x0575, "k'y"}, {0x0584, 0x0576, "k'n"}, {0x0584, 0x0577, "k's"},
    {0x0584, 0x0578, "k'o"}, {0x0584, 0x0579, "k'c'"}, {0x0584, 0x057A, "k'p"}, {0x0584, 0x057B, "k'j"},
    {0x0584, 0x057C, "k'r"}, {0x0584, 0x057D, "k's"}, {0x0584, 0x057E, "k'v"}, {0x0584, 0x057F, "k't"},
    {0x0584, 0x0580, "k'r"}, {0x0584, 0x0581, "k'c'"}, {0x0584, 0x0582, "k'w"}, {0x0584, 0x0583, "k'p'"},
    {0x0584, 0x0584, "k'k'"}, {0x0584, 0x0585, "k'o"}, {0x0584, 0x0586, "k'f"}, {0x0584, 0x0587, "k'ev"},
    {0x0585, 0x0539, "oT'"}, {0x0585, 0x0549, "oC'"}, {0x0585, 0x0551, "oC'"}, {0x0585, 0x0553, "oP'"},
    {0x0585, 0x0554, "oK'"}, {0x0585, 0x0569, "ot'"}, {0x0585, 0x0579, "oc'"}, {0x0585, 0x0581, "oc'"},
    {0x0585, 0x0583, "op'"}, {0x0585, 0x0584, "ok'"}, {0x0586, 0x0539, "fT'"}, {0x0586, 0x0549, "fC'"},
    {0x0586, 0x0551, "fC'"}, {0x0586, 0x0553, "fP'"}, {0x0586, 0x0554, "fK'"}, {0x0586, 0x0569, "ft'"},
    {0x0586, 0x0579, "fc'"}, {0x0586, 0x0581, "fc'"}, {0x0586, 0x0583, "fp'"}, {0x0586, 0x0584, "fk'"},
    {0x0587, 0x0539, "evT'"}, {0x0587, 0x0549, "evC'"}, {0x0587, 0x0551, "evC'"}, {0x0587, 0x0553, "evP'"},
    {0x0587, 0x0554, "evK'"}, {0x0587, 0x0569, "evt'"}, {0x0587, 0x0579, "evc'"}, {0x0587, 0x0581, "evc'"},
    {0x0587, 0x0583, "evp'"}, {0x0587, 0x0584, "evk'"}, {0x05B0, 0x05D0, "e'"}, {0x05B0, 0x05E2, "e'"},
    {0x05B1, 0x05D0, "e'"}, {0x05B1, 0x05E2, "e'"}, {0x05B2, 0x05D0, "a'"}, {0x05B2, 0x05E2, "a'"},
    {0x05B3, 0x05D0, "o'"}, {0x05B3, 0x05E2, "o'"}, {0x05B4, 0x05D0, "i'"}, {0x05B4, 0x05E2, "i'"},
    {0x05B5, 0x05D0, "e'"}, {0x05B5, 0x05E2, "e'"}, {0x05B6, 0x05D0, "e'"}, {0x05B6, 0x05E2, "e'"},
    {0x05B7, 0x05D0, "a'"}, {0x05B7, 0x05E2, "a'"}, {0x05B8, 0x05D0, "a'"}, {0x05B8, 0x05E2, "a'"},
    {0x05B9, 0x05D0, "o'"}, {0x05B9, 0x05E2, "o'"}, {0x05BB, 0x05D0, "u'"}, {0x05BB, 0x05E2, "u'"},
    {0x05D0, 0x05B0, "'e"}, {0x05D0, 0x05B1, "'e"}, {0x05D0, 0x05B2, "'a"}, {0x05D0, 0x05B3, "'o"},
    {0x05D0, 0x05B4, "'i"}, {0x05D0, 0x05B5, "'e"}, {0x05D0, 0x05B6, "'e"}, {0x05D0, 0x05B7, "'a"},
    {0x05D0, 0x05B8, "'a"}, {0x05D0, 0x05B9, "'o"}, {0x05D0, 0x05BB, "'u"}, {0x05D0, 0x05D0, "''"},
    {0x05D0, 0x05D1, "'b"}, {0x05D0, 0x05D2, "'g"}, {0x05D0, 0x05D3, "'d"}, {0x05D0, 0x05D4, "'h"},
    {0x05D0, 0x05D5, "'w"}, {0x05D0, 0x05D6, "'z"}, {0x05D0, 0x05D7, "'h"}, {0x05D0, 0x05D8, "'t"},
    {0x05D0, 0x05D9, "'y"}, {0x05D0, 0x05DA, "'k"}, {0x05D0, 0x05DB, "'k"}, {0x05D0, 0x05DC, "'l"},
    {0x05D0, 0x05DD, "'m"}, {0x05D0, 0x05DE, "'m"}, {0x05D0, 0x05DF, "'n"}, {0x05D0, 0x05E0, "'n"},
    {0x05D0, 0x05E1, "'s"}, {0x05D0, 0x05E2, "''"}, {0x05D0, 0x05E3, "'p"}, {0x05D0, 0x05E4, "'p"},
    {0x05D0, 0x05E5, "'z"}, {0x05D0, 0x05E6, "'z"}, {0x05D0, 0x05E7, "'q"}, {0x05D0, 0x05E8, "'r"},
    {0x05D0, 0x05E9, "'s"}, {0x05D0, 0x05EA, "'t"}, {0x05D1, 0x05D0, "b'"}, {0x05D1, 0x05E2, "b'"},
    {0x05D2, 0x05D0, "g'"}, {0x05D2, 0x05E2, "g'"}, {0x05D3, 0x05D0, "d'"}, {0x05D3, 0x05E2, "d'"},
    {0x05D4, 0x05D0, "h'"}, {0x05D4, 0x05E2, "h'"}, {0x05D5, 0x05D0, "w'"}, {0x05D5, 0x05E2, "w'"},
    {0x05D6, 0x05D0, "z'"}, {0x05D6, 0x05E2, "z'"}, {0x05D7, 0x05D0, "h'"}, {0x05D7, 0x05E2, "h'"},
    {0x05D8, 0x05D0, "t'"}, {0x05D8, 0x05E2, "t'"}, {0x05D9, 0x05D0, "y'"}, {0x05D9, 0x05E2, "y'"},
    {0x05DA, 0x05D0, "k'"}, {0x05DA, 0x05E2, "k'"}, {0x05DB, 0x05D0, "k'"}, {0x05DB, 0x05E2, "k'"},
    {0x05DC, 0x05D0, "l'"}, {0x05DC, 0x05E2, "l'"}, {0x05DD, 0x05D0, "m'"}, {0x05DD, 0x05E2, "m'"},
    {0x05DE, 0x05D0, "m'"}, {0x05DE, 0x05E2, "m'"}, {0x05DF, 0x05D0, "n'"}, {0x05DF, 0x05E2, "n'"},
    {0x05E0, 0x05D0, "n'"}, {0x05E0, 0x05E2, "n'"}, {0x05E1, 0x05D0, "s'"}, {0x05E1, 0x05E2, "s'"},
    {0x05E2, 0x05B0, "'e"}, {0x05E2, 0x05B1, "'e"}, {0x05E2, 0x05B2, "'a"}, {0x05E2, 0x05B3, "'o"},
    {0x05E2, 0x05B4, "'i"}, {0x05E2, 0x05B5, "'e"}, {0x05E2, 0x05B6, "'e"}, {0x05E2, 0x05B7, "'a"},
    {0x05E2, 0x05B8, "'a"}, {0x05E2, 0x05B9, "'o"}, {0x05E2, 0x05BB, "'u"}, {0x05E2, 0x05D0, "''"},
    {0x05E2, 0x05D1, "'b"}, {0x05E2, 0x05D2, "'g"}, {0x05E2, 0x05D3, "'d"}, {0x05E2, 0x05D4, "'h"},
    {0x05E2, 0x05D5, "'w"}, {0x05E2, 0x05D6, "'z"}, {0x05E2, 0x05D7, "'h"}, {0x05E2, 0x05D8, "'t"},
    {0x05E2, 0x05D9, "'y"}, {0x05E2, 0x05DA, "'k"}, {0x05E2, 0x05DB, "'k"}, {0x05E2, 0x05DC, "'l"},
    {0x05E2, 0x05DD, "'m"}, {0x05E2, 0x05DE, "'m"}, {0x05E2, 0x05DF, "'n"}, {0x05E2, 0x05E0, "'n"},
    {0x05E2, 0x05E1, "'s"}, {0x05E2, 0x05E2, "''"}, {0x05E2, 0x05E3, "'p"}, {0x05E2, 0x05E4, "'p"},
    {0x05E2, 0x05E5, "'z"}, {0x05E2, 0x05E6, "'z"}, {0x05E2, 0x05E7, "'q"}, {0x05E2, 0x05E8, "'r"},
    {0x05E2, 0x05E9, "'s"}, {0x05E2, 0x05EA, "'t"}, {0x05E3, 0x05D0, "p'"}, {0x05E3, 0x05E2, "p'"},
    {0x05E4, 0x05D0, "p'"}, {0x05E4, 0x05E2, "p'"}, {0x05E5, 0x05D0, "z'"}, {0x05E5, 0x05E2, "z'"},
    {0x05E6, 0x05D0, "z'"}, {0x05E6, 0x05E2, "z'"}, {0x05E7, 0x05D0, "q'"}, {0x05E7, 0x05E2, "q'"},
    {0x05E8, 0x05D0, "r'"}, {0x05E8, 0x05E2, "r'"}, {0x05E9, 0x05D0, "s'"}, {0x05E9, 0x05E2, "s'"},
    {0x05EA, 0x05D0, "t'"}, {0x05EA, 0x05E2, "t'"}, {0x0622, 0x064E, "aa"}, {0x0622, 0x064F, "au"},
    {0x0622, 0x0650, "ai"}, {0x0623, 0x064E, "aa"}, {0x0623, 0x064F, "au"}, {0x0623, 0x0650, "ai"},
    {0x0624, 0x064E, "wa"}, {0x0624, 0x064F, "wu"}, {0x0624, 0x0650, "wi"}, {0x0625, 0x064E, "aa"},
    {0x0625, 0x064F, "au"}, {0x0625, 0x0650, "ai"}, {0x0626, 0x064E, "ya"}, {0x0626, 0x064F, "yu"},
    {0x0626, 0x0650, "yi"}, {0x0627, 0x064E, "aa"}, {0x0627, 0x064F, "au"}, {0x0627, 0x0650, "ai"},
    {0x0628, 0x064E, "ba"}, {0x0628, 0x064F, "bu"}, {0x0628, 0x0650, "bi"}, {0x0629, 0x064E, "ta"},
    {0x0629, 0x064F, "tu"}, {0x0629, 0x0650, "ti"}, {0x062A, 0x064E, "ta"}, {0x062A, 0x064F, "tu"},
    {0x062A, 0x0650, "ti"}, {0x062B, 0x064E, "tha"}, {0x062B, 0x064F, "thu"}, {0x062B, 0x0650, "thi"},
    {0x062C, 0x064E, "ja"}, {0x062C, 0x064F, "ju"}, {0x062C, 0x0650, "ji"}, {0x062D, 0x064E, "ha"},
    {0x062D, 0x064F, "hu"}, {0x062D, 0x0650, "hi"}, {0x062E, 0x064E, "kha"}, {0x062E, 0x064F, "khu"},
    {0x062E, 0x0650, "khi"}, {0x062F, 0x064E, "da"}, {0x062F, 0x064F, "du"}, {0x062F, 0x0650, "di"},
    {0x0630, 0x064E, "dha"}, {0x0630, 0x064F, "dhu"}, {0x0630, 0x0650, "dhi"}, {0x0631, 0x064E, "ra"},
    {0x0631, 0x064F, "ru"}, {0x0631, 0x0650, "ri"}, {0x0632, 0x064E, "za"}, {0x0632, 0x064F, "zu"},
    {0x0632, 0x0650, "zi"}, {0x0633, 0x064E, "sa"}, {0x0633, 0x064F, "su"}, {0x0633, 0x0650, "si"},
    {0x0634, 0x064E, "sha"}, {0x0634, 0x064F, "shu"}, {0x0634, 0x0650, "shi"}, {0x0635, 0x064E, "sa"},
    {0x0635, 0x064F, "su"}, {0x0635, 0x0650, "si"}, {0x0636, 0x064E, "da"}, {0x0636, 0x064F, "du"},
    {0x0636, 0x0650, "di"}, {0x0637, 0x064E, "ta"}, {0x0637, 0x064F, "tu"}, {0x0637, 0x0650, "ti"},
    {0x0638, 0x064E, "za"}, {0x0638, 0x064F, "zu"}, {0x0638, 0x0650, "zi"}, {0x063A, 0x064E, "gha"},
    {0x063A, 0x064F, "ghu"}, {0x063A, 0x0650, "ghi"}, {0x0641, 0x064E, "fa"}, {0x0641, 0x064F, "fu"},
    {0x0641, 0x0650, "fi"}, {0x0642, 0x064E, "qa"}, {0x0642, 0x064F, "qu"}, {0x0642, 0x0650, "qi"},
    {0x0643, 0x064E, "ka"}, {0x0643, 0x064F, "ku"}, {0x0643, 0x0650, "ki"}, {0x0644, 0x064E, "la"},
    {0x0644, 0x064F, "lu"}, {0x0644, 0x0650, "li"}, {0x0645, 0x064E, "ma"}, {0x0645, 0x064F, "mu"},
    {0x0645, 0x0650, "mi"}, {0x0646, 0x064E, "na"}, {0x0646, 0x064F, "nu"}, {0x0646, 0x0650, "ni"},
    {0x0647, 0x064E, "ha"}, {0x0647, 0x064F, "hu"}, {0x0647, 0x0650, "hi"}, {0x0648, 0x064E, "wa"},
    {0x0648, 0x064F, "wu"}, {0x0648, 0x0650, "wi"}, {0x0649, 0x064E, "ya"}, {0x0649, 0x064F, "yu"},
    {0x0649, 0x0650, "yi"}, {0x064A, 0x064E, "ya"}, {0x064A, 0x064F, "yu"}, {0x064A, 0x0650, "yi"},
    {0x064E, 0x0624, "aw"}, {0x064E, 0x0626, "ay"}, {0x064E, 0x0628, "ab"}, {0x064E, 0x0629, "at"},
    {0x064E, 0x062A, "at"}, {0x064E, 0x062B, "ath"}, {0x064E, 0x062C, "aj"}, {0x064E, 0x062D, "ah"},
    {0x064E, 0x062E, "akh"}, {0x064E, 0x062F, "ad"}, {0x064E, 0x0630, "adh"}, {0x064E, 0x0631, "ar"},
    {0x064E, 0x0632, "az"}, {0x064E, 0x0633, "as"}, {0x064E, 0x0634, "ash"}, {0x064E, 0x0635, "as"},
    {0x064E, 0x0636, "ad"}, {0x064E, 0x0637, "at"}, {0x064E, 0x0638, "az"}, {0x064E, 0x063A, "agh"},
    {0x064E, 0x0641, "af"}, {0x064E, 0x0642, "aq"}, {0x064E, 0x0643, "ak"}, {0x064E, 0x0644, "al"},
    {0x064E, 0x0645, "am"}, {0x064E, 0x0646, "an"}, {0x064E, 0x0647, "ah"}, {0x064E, 0x0648, "aw"},
    {0x064E, 0x0649, "ay"}, {0x064E, 0x064A, "ay"}, {0x064F, 0x0622, "ua"}, {0x064F, 0x0623, "ua"},
    {0x064F, 0x0624, "u"}, {0x064F, 0x0625, "ua"}, {0x064F, 0x0626, "uy"}, {0x064F, 0x0627, "ua"},
    {0x064F, 0x0628, "ub"}, {0x064F, 0x0629, "ut"}, {0x064F, 0x062A, "ut"}, {0x064F, 0x062B, "uth"},
    {0x064F, 0x062C, "uj"}, {0x064F, 0x062D, "uh"}, {0x064F, 0x062E, "ukh"}, {0x064F, 0x062F, "ud"},
    {0x064F, 0x0630, "udh"}, {0x064F, 0x0631, "ur"}, {0x064F, 0x0632, "uz"}, {0x064F, 0x0633, "us"},
    {0x064F, 0x0634, "ush"}, {0x064F, 0x0635, "us"}, {0x064F, 0x0636, "ud"}, {0x064F, 0x0637, "ut"},
    {0x064F, 0x0638, "uz"}, {0x064F, 0x063A, "ugh"}, {0x064F, 0x0641, "uf"}, {0x064F, 0x0642, "uq"},
    {0x064F, 0x0643, "uk"}, {0x064F, 0x0644, "ul"}, {0x064F, 0x0645, "um"}, {0x064F, 0x0646, "un"},
    {0x064F, 0x0647, "uh"}, {0x064F, 0x0648, "u"}, {0x064F, 0x0649, "uy"}, {0x064F, 0x064A, "uy"},
    {0x0650, 0x0622, "ia"}, {0x0650, 0x0623, "ia"}, {0x0650, 0x0624, "iw"}, {0x0650, 0x0625, "ia"},
    {0x0650, 0x0626, "i"}, {0x0650, 0x0627, "ia"}, {0x0650, 0x0628, "ib"}, {0x0650, 0x0629, "it"},
    {0x0650, 0x062A, "it"}, {0x0650, 0x062B, "ith"}, {0x0650, 0x062C, "ij"}, {0x0650, 0x062D, "ih"},
    {0x0650, 0x062E, "ikh"}, {0x0650, 0x062F, "id"}, {0x0650, 0x0630, "idh"}, {0x0650, 0x0631, "ir"},
    {0x0650, 0x0632, "iz"}, {0x0650, 0x0633, "is"}, {0x0650, 0x0634, "ish"}, {0x0650, 0x0635, "is"},
    {0x0650, 0x0636, "id"}, {0x0650, 0x0637, "it"}, {0x0650, 0x0638, "iz"}, {0x0650, 0x063A, "igh"},
    {0x0650, 0x0641, "if"}, {0x0650, 0x0642, "iq"}, {0x0650, 0x0643, "ik"}, {0x0650, 0x0644, "il"},
    {0x0650, 0x0645, "im"}, {0x0650, 0x0646, "in"}, {0x0650, 0x0647, "ih"}, {0x0650, 0x0648, "iw"},
    {0x0650, 0x0649, "iy"}, {0x0650, 0x064A, "i"}, {0x0901, 0x0904, "m"}, {0x0901, 0x0905, "ma"},
    {0x0901, 0x0906, "ma"}, {0x0901, 0x0907, "mi"}, {0x0901, 0x0908, "mi"}, {0x0901, 0x0909, "mu"},
    {0x0901, 0x090A, "mu"}, {0x0901, 0x090B, "mr"}, {0x0901, 0x090C, "ml"}, {0x0901, 0x090D, "me"},
    {0x0901, 0x090E, "me"}, {0x0901, 0x090F, "me"}, {0x0901, 0x0910, "mai"}, {0x0901, 0x0911, "mo"},
    {0x0901, 0x0912, "mo"}, {0x0901, 0x0913, "mo"}, {0x0901, 0x0914, "mau"}, {0x0901, 0x0915, "mka"},
    {0x0901, 0x0916, "mkha"}, {0x0901, 0x0917, "mga"}, {0x0901, 0x0918, "mgha"}, {0x0901, 0x0919, "mna"},
    {0x0901, 0x091A, "mca"}, {0x0901, 0x091B, "mcha"}, {0x0901, 0x091C, "mja"}, {0x0901, 0x091D, "mjha"},
    {0x0901, 0x091E, "mna"}, {0x0901, 0x091F, "mta"}, {0x0901, 0x0920, "mtha"}, {0x0901, 0x0921, "mda"},
    {0x0901, 0x0922, "mdha"}, {0x0901, 0x0923, "mna"}, {0x0901, 0x0924, "mta"}, {0x0901, 0x0925, "mtha"},
    {0x0901, 0x0926, "mda"}, {0x0901, 0x0927, "mdha"}, {0x0901, 0x0928, "mna"}, {0x0901, 0x0929, "mna"},
    {0x0901, 0x092A, "mpa"}, {0x0901, 0x092B, "mpha"}, {0x0901, 0x092C, "mba"}, {0x0901, 0x092D, "mbha"},
    {0x0901, 0x092E, "mma"}, {0x0901, 0x092F, "mya"}, {0x0901, 0x0930, "mra"}, {0x0901, 0x0931, "mra"},
    {0x0901, 0x0932, "mla"}, {0x0901, 0x0933, "mla"}, {0x0901, 0x0934, "mla"}, {0x0901, 0x0935, "mva"},
    {0x0901, 0x0936, "msa"}, {0x0901, 0x0937, "msa"}, {0x0901, 0x0938, "msa"}, {0x0901, 0x0939, "mha"},
    {0x0901, 0x093D, "m"}, {0x0901, 0x0950, "m'om"}, {0x0901, 0x0958, "mqa"}, {0x0901, 0x0959, "mkha"},
    {0x0901, 0x095A, "mga"}, {0x0901, 0x095B, "mza"}, {0x0901, 0x095C, "mra"}, {0x0901, 0x095D, "mrha"},
    {0x0901, 0x095E, "mfa"}, {0x0901, 0x095F, "mya"}, {0x0901, 0x0960, "mr"}, {0x0901, 0x0961, "ml"},
    {0x0901, 0x0964, "m."}, {0x0901, 0x0965, "m."}, {0x0901, 0x0966, "m0"}, {0x0901, 0x0967, "m1"},
    {0x0901, 0x0968, "m2"}, {0x0901, 0x0969, "m3"}, {0x0901, 0x096A, "m4"}, {0x0901, 0x096B, "m5"},
    {0x0901, 0x096C, "m6"}, {0x0901, 0x096D, "m7"}, {0x0901, 0x096E, "m8"}, {0x0901, 0x096F, "m9"},
    {0x0902, 0x0904, "m"}, {0x0902, 0x0905, "ma"}, {0x0902, 0x0906, "ma"}, {0x0902, 0x0907, "mi"},
    {0x0902, 0x0908, "mi"}, {0x0902, 0x0909, "mu"}, {0x0902, 0x090A, "mu"}, {0x0902, 0x090B, "mr"},
    {0x0902, 0x090C, "ml"}, {0x0902, 0x090D, "me"}, {0x0902, 0x090E, "me"}, {0x0902, 0x090F, "me"},
    {0x0902, 0x0910, "mai"}, {0x0902, 0x0911, "mo"}, {0x0902, 0x0912, "mo"}, {0x0902, 0x0913, "mo"},
    {0x0902, 0x0914, "mau"}, {0x0902, 0x0915, "nka"}, {0x0902, 0x0916, "nkha"}, {0x0902, 0x0917, "nga"},
    {0x0902, 0x0918, "ngha"}, {0x0902, 0x0919, "nna"}, {0x0902, 0x091A, "nca"}, {0x0902, 0x091B, "ncha"},
    {0x0902, 0x091C, "nja"}, {0x0902, 0x091D, "njha"}, {0x0902, 0x091E, "nna"}, {0x0902, 0x091F, "nta"},
    {0x0902, 0x0920, "ntha"}, {0x0902, 0x0921, "nda"}, {0x0902, 0x0922, "ndha"}, {0x0902, 0x0923, "nna"},
    {0x0902, 0x0924, "nta"}, {0x0902, 0x0925, "ntha"}, {0x0902, 0x0926, "nda"}, {0x0902, 0x0927, "ndha"},
    {0x0902, 0x0928, "nna"}, {0x0902, 0x0929, "nna"}, {0x0902, 0x092A, "mpa"}, {0x0902, 0x092B, "mpha"},
    {0x0902, 0x092C, "mba"}, {0x0902, 0x092D, "mbha"}, {0x0902, 0x092E, "mma"}, {0x0902, 0x092F, "nya"},
    {0x0902, 0x0930, "nra"}, {0x0902, 0x0931, "nra"}, {0x0902, 0x0932, "nla"}, {0x0902, 0x0933, "nla"},
    {0x0902, 0x0934, "nla"}, {0x0902, 0x0935, "nva"}, {0x0902, 0x0936, "nsa"}, {0x0902, 0x0937, "nsa"},
    {0x0902, 0x0938, "nsa"}, {0x0902, 0x0939, "nha"}, {0x0902, 0x093D, "m"}, {0x0902, 0x0950, "m'om"},
    {0x0902, 0x0958, "nqa"}, {0x0902, 0x0959, "nkha"}, {0x0902, 0x095A, "nga"}, {0x0902, 0x095B, "nza"},
    {0x0902, 0x095C, "nra"}, {0x0902, 0x095D, "nrha"}, {0x0902, 0x095E, "mfa"}, {0x0902, 0x095F, "nya"},
    {0x0902, 0x0960, "mr"}, {0x0902, 0x0961, "ml"}, {0x0902, 0x0964, "m."}, {0x0902, 0x0965, "m."},
    {0x0902, 0x0966, "m0"}, {0x0902, 0x0967, "m1"}, {0x0902, 0x0968, "m2"}, {0x0902, 0x0969, "m3"},
    {0x0902, 0x096A, "m4"}, {0x0902, 0x096B, "m5"}, {0x0902, 0x096C, "m6"}, {0x0902, 0x096D, "m7"},
    {0x0902, 0x096E, "m8"}, {0x0902, 0x096F, "m9"}, {0x0903, 0x0904, "h"}, {0x0903, 0x0905, "ha"},
    {0x0903, 0x0906, "ha"}, {0x0903, 0x0907, "hi"}, {0x0903, 0x0908, "hi"}, {0x0903, 0x0909, "hu"},
    {0x0903, 0x090A, "hu"}, {0x0903, 0x090B, "hr"}, {0x0903, 0x090C, "hl"}, {0x0903, 0x090D, "he"},
    {0x0903, 0x090E, "he"}, {0x0903, 0x090F, "he"}, {0x0903, 0x0910, "hai"}, {0x0903, 0x0911, "ho"},
    {0x0903, 0x0912, "ho"}, {0x0903, 0x0913, "ho"}, {0x0903, 0x0914, "hau"}, {0x0903, 0x0915, "hka"},
    {0x0903, 0x0916, "hkha"}, {0x0903, 0x0917, "hga"}, {0x0903, 0x0918, "hgha"}, {0x0903, 0x0919, "hna"},
    {0x0903, 0x091A, "hca"}, {0x0903, 0x091B, "hcha"}, {0x0903, 0x091C, "hja"}, {0x0903, 0x091D, "hjha"},
    {0x0903, 0x091E, "hna"}, {0x0903, 0x091F, "hta"}, {0x0903, 0x0920, "htha"}, {0x0903, 0x0921, "hda"},
    {0x0903, 0x0922, "hdha"}, {0x0903, 0x0923, "hna"}, {0x0903, 0x0924, "hta"}, {0x0903, 0x0925, "htha"},
    {0x0903, 0x0926, "hda"}, {0x0903, 0x0927, "hdha"}, {0x0903, 0x0928, "hna"}, {0x0903, 0x0929, "hna"},
    {0x0903, 0x092A, "hpa"}, {0x0903, 0x092B, "hpha"}, {0x0903, 0x092C, "hba"}, {0x0903, 0x092D, "hbha"},
    {0x0903, 0x092E, "hma"}, {0x0903, 0x092F, "hya"}, {0x0903, 0x0930, "hra"}, {0x0903, 0x0931, "hra"},
    {0x0903, 0x0932, "hla"}, {0x0903, 0x0933, "hla"}, {0x0903, 0x0934, "hla"}, {0x0903, 0x0935, "hva"},
    {0x0903, 0x0936, "hsa"}, {0x0903, 0x0937, "hsa"}, {0x0903, 0x0938, "hsa"}, {0x0903, 0x0939, "hha"},
    {0x0903, 0x093D, "h"}, {0x0903, 0x0950, "h'om"}, {0x0903, 0x0958, "hqa"}, {0x0903, 0x0959, "hkha"},
    {0x0903, 0x095A, "hga"}, {0x0903, 0x095B, "hza"}, {0x0903, 0x095C, "hra"}, {0x0903, 0x095D, "hrha"},
    {0x0903, 0x095E, "hfa"}, {0x0903, 0x095F, "hya"}, {0x0903, 0x0960, "hr"}, {0x0903, 0x0961, "hl"},
    {0x0903, 0x0964, "h."}, {0x0903, 0x0965, "h."}, {0x0903, 0x0966, "h0"}, {0x0903, 0x0967, "h1"},
    {0x0903, 0x0968, "h2"}, {0x0903, 0x0969, "h3"}, {0x0903, 0x096A, "h4"}, {0x0903, 0x096B, "h5"},
    {0x0903, 0x096C, "h6"}, {0x0903, 0x096D, "h7"}, {0x0903, 0x096E, "h8"}, {0x0903, 0x096F, "h9"},
    {0x0904, 0x0901, "m"}, {0x0904, 0x0902, "m"}, {0x0904, 0x0903, "h"}, {0x0904, 0x0950, "'om"},
    {0x0904, 0x0951, ""}, {0x0904, 0x0952, ""}, {0x0904, 0x0953, ""}, {0x0904, 0x0954, ""},
    {0x0904, 0x0964, "."}, {0x0904, 0x0965, "."}, {0x0905, 0x0901, "am"}, {0x0905, 0x0902, "am"},
    {0x0905, 0x0903, "ah"}, {0x0905, 0x0950, "a'om"}, {0x0905, 0x0951, "a"}, {0x0905, 0x0952, "a"},
    {0x0905, 0x0953, "a"}, {0x0905, 0x0954, "a"}, {0x0905, 0x0964, "a."}, {0x0905, 0x0965, "a."},
    {0x0906, 0x0901, "am"}, {0x0906, 0x0902, "am"}, {0x0906, 0x0903, "ah"}, {0x0906, 0x0950, "a'om"},
    {0x0906, 0x0951, "a"}, {0x0906, 0x0952, "a"}, {0x0906, 0x0953, "a"}, {0x0906, 0x0954, "a"},
    {0x0906, 0x0964, "a."}, {0x0906, 0x0965, "a."}, {0x0907, 0x0901, "im"}, {0x0907, 0x0902, "im"},
    {0x0907, 0x0903, "ih"}, {0x0907, 0x0950, "i'om"}, {0x0907, 0x0951, "i"}, {0x0907, 0x0952, "i"},
    {0x0907, 0x0953, "i"}, {0x0907, 0x0954, "i"}, {0x0907, 0x0964, "i."}, {0x0907, 0x0965, "i."},
    {0x0908, 0x0901, "im"}, {0x0908, 0x0902, "im"}, {0x0908, 0x0903, "ih"}, {0x0908, 0x0950, "i'om"},
    {0x0908, 0x0951, "i"}, {0x0908, 0x0952, "i"}, {0x0908, 0x0953, "i"}, {0x0908, 0x0954, "i"},
    {0x0908, 0x0964, "i."}, {0x0908, 0x0965, "i."}, {0x0909, 0x0901, "um"}, {0x0909, 0x0902, "um"},
    {0x0909, 0x0903, "uh"}, {0x0909, 0x0950, "u'om"}, {0x0909, 0x0951, "u"}, {0x0909, 0x0952, "u"},
    {0x0909, 0x0953, "u"}, {0x0909, 0x0954, "u"}, {0x0909, 0x0964, "u."}, {0x0909, 0x0965, "u."},
    {0x090A, 0x0901, "um"}, {0x090A, 0x0902, "um"}, {0x090A, 0x0903, "uh"}, {0x090A, 0x0950, "u'om"},
    {0x090A, 0x0951, "u"}, {0x090A, 0x0952, "u"}, {0x090A, 0x0953, "u"}, {0x090A, 0x0954, "u"},
    {0x090A, 0x0964, "u."}, {0x090A, 0x0965, "u."}, {0x090B, 0x0901, "rm"}, {0x090B, 0x0902, "rm"},
    {0x090B, 0x0903, "rh"}, {0x090B, 0x0950, "r'om"}, {0x090B, 0x0951, "r"}, {0x090B, 0x0952, "r"},
    {0x090B, 0x0953, "r"}, {0x090B, 0x0954, "r"}, {0x090B, 0x0964, "r."}, {0x090B, 0x0965, "r."},
    {0x090C, 0x0901, "lm"}, {0x090C, 0x0902, "lm"}, {0x090C, 0x0903, "lh"}, {0x090C, 0x0950, "l'om"},
    {0x090C, 0x0951, "l"}, {0x090C, 0x0952, "l"}, {0x090C, 0x0953, "l"}, {0x090C, 0x0954, "l"},
    {0x090C, 0x0964, "l."}, {0x090C, 0x0965, "l."}, {0x090D, 0x0901, "em"}, {0x090D, 0x0902, "em"},
    {0x090D, 0x0903, "eh"}, {0x090D, 0x0950, "e'om"}, {0x090D, 0x0951, "e"}, {0x090D, 0x0952, "e"},
    {0x090D, 0x0953, "e"}, {0x090D, 0x0954, "e"}, {0x090D, 0x0964, "e."}, {0x090D, 0x0965, "e."},
    {0x090E, 0x0901, "em"}, {0x090E, 0x0902, "em"}, {0x090E, 0x0903, "eh"}, {0x090E, 0x0950, "e'om"},
    {0x090E, 0x0951, "e"}, {0x090E, 0x0952, "e"}, {0x090E, 0x0953, "e"}, {0x090E, 0x0954, "e"},
    {0x090E, 0x0964, "e."}, {0x090E, 0x0965, "e."}, {0x090F, 0x0901, "em"}, {0x090F, 0x0902, "em"},
    {0x090F, 0x0903, "eh"}, {0x090F, 0x0950, "e'om"}, {0x090F, 0x0951, "e"}, {0x090F, 0x0952, "e"},
    {0x090F, 0x0953, "e"}, {0x090F, 0x0954, "e"}, {0x090F, 0x0964, "e."}, {0x090F, 0x0965, "e."},
    {0x0910, 0x0901, "aim"}, {0x0910, 0x0902, "aim"}, {0x0910, 0x0903, "aih"}, {0x0910, 0x0950, "ai'om"},
    {0x0910, 0x0951, "ai"}, {0x0910, 0x0952, "ai"}, {0x0910, 0x0953, "ai"}, {0x0910, 0x0954, "ai"},
    {0x0910, 0x0964, "ai."}, {0x0910, 0x0965, "ai."}, {0x0911, 0x0901, "om"}, {0x0911, 0x0902, "om"},
    {0x0911, 0x0903, "oh"}, {0x0911, 0x0950, "o'om"}, {0x0911, 0x0951, "o"}, {0x0911, 0x0952, "o"},
    {0x0911, 0x0953, "o"}, {0x0911, 0x0954, "o"}, {0x0911, 0x0964, "o."}, {0x0911, 0x0965, "o."},
    {0x0912, 0x0901, "om"}, {0x0912, 0x0902, "om"}, {0x0912, 0x0903, "oh"}, {0x0912, 0x0950, "o'om"},
    {0x0912, 0x0951, "o"}, {0x0912, 0x0952, "o"}, {0x0912, 0x0953, "o"}, {0x0912, 0x0954, "o"},
    {0x0912, 0x0964, "o."}, {0x0912, 0x0965, "o."}, {0x0913, 0x0901, "om"}, {0x0913, 0x0902, "om"},
    {0x0913, 0x0903, "oh"}, {0x0913, 0x0950, "o'om"}, {0x0913, 0x0951, "o"}, {0x0913, 0x0952, "o"},
    {0x0913, 0x0953, "o"}, {0x0913, 0x0954, "o"}, {0x0913, 0x0964, "o."}, {0x0913, 0x0965, "o."},
    {0x0914, 0x0901, "aum"}, {0x0914, 0x0902, "aum"}, {0x0914, 0x0903, "auh"}, {0x0914, 0x0950, "au'om"},
    {0x0914, 0x0951, "au"}, {0x0914, 0x0952, "au"}, {0x0914, 0x0953, "au"}, {0x0914, 0x0954, "au"},
    {0x0914, 0x0964, "au."}, {0x0914, 0x0965, "au."}, {0x0915, 0x093C, "qa"}, {0x0915, 0x0950, "ka'om"},
    {0x0915, 0x0964, "ka."}, {0x0915, 0x0965, "ka."}, {0x0916, 0x0950, "kha'om"}, {0x0916, 0x0964, "kha."},
    {0x0916, 0x0965, "kha."}, {0x0917, 0x0950, "ga'om"}, {0x0917, 0x0964, "ga."}, {0x0917, 0x0965, "ga."},
    {0x0918, 0x0950, "gha'om"}, {0x0918, 0x0964, "gha."}, {0x0918, 0x0965, "gha."}, {0x0919, 0x0950, "na'om"},
    {0x0919, 0x0964, "na."}, {0x0919, 0x0965, "na."}, {0x091A, 0x0950, "ca'om"}, {0x091A, 0x0964, "ca."},
    {0x091A, 0x0965, "ca."}, {0x091B, 0x0950, "cha'om"}, {0x091B, 0x0964, "cha."}, {0x091B, 0x0965, "cha."},
    {0x091C, 0x093C, "za"}, {0x091C, 0x0950, "ja'om"}, {0x091C, 0x0964, "ja."}, {0x091C, 0x0965, "ja."},
    {0x091D, 0x0950, "jha'om"}, {0x091D, 0x0964, "jha."}, {0x091D, 0x0965, "jha."}, {0x091E, 0x0950, "na'om"},
    {0x091E, 0x0964, "na."}, {0x091E, 0x0965, "na."}, {0x091F, 0x0950, "ta'om"}, {0x091F, 0x0964, "ta."},
    {0x091F, 0x0965, "ta."}, {0x0920, 0x0950, "tha'om"}, {0x0920, 0x0964, "tha."}, {0x0920, 0x0965, "tha."},
    {0x0921, 0x093C, "ra"}, {0x0921, 0x0950, "da'om"}, {0x0921, 0x0964, "da."}, {0x0921, 0x0965, "da."},
    {0x0922, 0x093C, "rha"}, {0x0922, 0x0950, "dha'om"}, {0x0922, 0x0964, "dha."}, {0x0922, 0x0965, "dha."},
    {0x0923, 0x0950, "na'om"}, {0x0923, 0x0964, "na."}, {0x0923, 0x0965, "na."}, {0x0924, 0x0950, "ta'om"},
    {0x0924, 0x0964, "ta."}, {0x0924, 0x0965, "ta."}, {0x0925, 0x0950, "tha'om"}, {0x0925, 0x0964, "tha."},
    {0x0925, 0x0965, "tha."}, {0x0926, 0x0950, "da'om"}, {0x0926, 0x0964, "da."}, {0x0926, 0x0965, "da."},
    {0x0927, 0x0950, "dha'om"}, {0x0927, 0x0964, "dha."}, {0x0927, 0x0965, "dha."}, {0x0928, 0x0950, "na'om"},
    {0x0928, 0x0964, "na."}, {0x0928, 0x0965, "na."}, {0x0929, 0x0950, "na'om"}, {0x0929, 0x0964, "na."},
    {0x0929, 0x0965, "na."}, {0x092A, 0x0950, "pa'om"}, {0x092A, 0x0964, "pa."}, {0x092A, 0x0965, "pa."},
    {0x092B, 0x093C, "fa"}, {0x092B, 0x0950, "pha'om"}, {0x092B, 0x0964, "pha."}, {0x092B, 0x0965, "pha."},
    {0x092C, 0x0950, "ba'om"}, {0x092C, 0x0964, "ba."}, {0x092C, 0x0965, "ba."}, {0x092D, 0x0950, "bha'om"},
    {0x092D, 0x0964, "bha."}, {0x092D, 0x0965, "bha."}, {0x092E, 0x0950, "ma'om"}, {0x092E, 0x0964, "ma."},
    {0x092E, 0x0965, "ma."}, {0x092F, 0x0950, "ya'om"}, {0x092F, 0x0964, "ya."}, {0x092F, 0x0965, "ya."},
    {0x0930, 0x0950, "ra'om"}, {0x0930, 0x0964, "ra."}, {0x0930, 0x0965, "ra."}, {0x0931, 0x0950, "ra'om"},
    {0x0931, 0x0964, "ra."}, {0x0931, 0x0965, "ra."}, {0x0932, 0x0950, "la'om"}, {0x0932, 0x0964, "la."},
    {0x0932, 0x0965, "la."}, {0x0933, 0x0950, "la'om"}, {0x0933, 0x0964, "la."}, {0x0933, 0x0965, "la."},
    {0x0934, 0x0950, "la'om"}, {0x0934, 0x0964, "la."}, {0x0934, 0x0965, "la."}, {0x0935, 0x0950, "va'om"},
    {0x0935, 0x0964, "va."}, {0x0935, 0x0965, "va."}, {0x0936, 0x0950, "sa'om"}, {0x0936, 0x0964, "sa."},
    {0x0936, 0x0965, "sa."}, {0x0937, 0x0950, "sa'om"}, {0x0937, 0x0964, "sa."}, {0x0937, 0x0965, "sa."},
    {0x0938, 0x0950, "sa'om"}, {0x0938, 0x0964, "sa."}, {0x0938, 0x0965, "sa."}, {0x0939, 0x0950, "ha'om"},
    {0x0939, 0x0964, "ha."}, {0x0939, 0x0965, "ha."}, {0x093C, 0x0950, "'om"}, {0x093C, 0x0964, "."},
    {0x093C, 0x0965, "."}, {0x094D, 0x0950, "'om"}, {0x094D, 0x0964, "."}, {0x094D, 0x0965, "."},
    {0x0950, 0x0901, "'omm"}, {0x0950, 0x0902, "'omm"}, {0x0950, 0x0903, "'omh"}, {0x0950, 0x0904, "'om"},
    {0x0950, 0x0905, "'oma"}, {0x0950, 0x0906, "'oma"}, {0x0950, 0x0907, "'omi"}, {0x0950, 0x0908, "'omi"},
    {0x0950, 0x0909, "'omu"}, {0x0950, 0x090A, "'omu"}, {0x0950, 0x090B, "'omr"}, {0x0950, 0x090C, "'oml"},
    {0x0950, 0x090D, "'ome"}, {0x0950, 0x090E, "'ome"}, {0x0950, 0x090F, "'ome"}, {0x0950, 0x0910, "'omai"},
    {0x0950, 0x0911, "'omo"}, {0x0950, 0x0912, "'omo"}, {0x0950, 0x0913, "'omo"}, {0x0950, 0x0914, "'omau"},
    {0x0950, 0x0915, "'omka"}, {0x0950, 0x0916, "'omkha"}, {0x0950, 0x0917, "'omga"},
    {0x0950, 0x0918, "'omgha"}, {0x0950, 0x0919, "'omna"}, {0x0950, 0x091A, "'omca"},
    {0x0950, 0x091B, "'omcha"}, {0x0950, 0x091C, "'omja"}, {0x0950, 0x091D, "'omjha"},
    {0x0950, 0x091E, "'omna"}, {0x0950, 0x091F, "'omta"}, {0x0950, 0x0920, "'omtha"}, {0x0950, 0x0921, "'omda"},
    {0x0950, 0x0922, "'omdha"}, {0x0950, 0x0923, "'omna"}, {0x0950, 0x0924, "'omta"},
    {0x0950, 0x0925, "'omtha"}, {0x0950, 0x0926, "'omda"}, {0x0950, 0x0927, "'omdha"},
    {0x0950, 0x0928, "'omna"}, {0x0950, 0x0929, "'omna"}, {0x0950, 0x092A, "'ompa"}, {0x0950, 0x092B, "'ompha"},
    {0x0950, 0x092C, "'omba"}, {0x0950, 0x092D, "'ombha"}, {0x0950, 0x092E, "'omma"}, {0x0950, 0x092F, "'omya"},
    {0x0950, 0x0930, "'omra"}, {0x0950, 0x0931, "'omra"}, {0x0950, 0x0932, "'omla"}, {0x0950, 0x0933, "'omla"},
    {0x0950, 0x0934, "'omla"}, {0x0950, 0x0935, "'omva"}, {0x0950, 0x0936, "'omsa"}, {0x0950, 0x0937, "'omsa"},
    {0x0950, 0x0938, "'omsa"}, {0x0950, 0x0939, "'omha"}, {0x0950, 0x093D, "'om"}, {0x0950, 0x093E, "'oma"},
    {0x0950, 0x093F, "'omi"}, {0x0950, 0x0940, "'omi"}, {0x0950, 0x0941, "'omu"}, {0x0950, 0x0942, "'omu"},
    {0x0950, 0x0943, "'omr"}, {0x0950, 0x0944, "'omr"}, {0x0950, 0x0945, "'ome"}, {0x0950, 0x0946, "'ome"},
    {0x0950, 0x0947, "'ome"}, {0x0950, 0x0948, "'omai"}, {0x0950, 0x0949, "'omo"}, {0x0950, 0x094A, "'omo"},
    {0x0950, 0x094B, "'omo"}, {0x0950, 0x094C, "'omau"}, {0x0950, 0x0950, "'om'om"}, {0x0950, 0x0951, "'om"},
    {0x0950, 0x0952, "'om"}, {0x0950, 0x0953, "'om"}, {0x0950, 0x0954, "'om"}, {0x0950, 0x0958, "'omqa"},
    {0x0950, 0x0959, "'omkha"}, {0x0950, 0x095A, "'omga"}, {0x0950, 0x095B, "'omza"}, {0x0950, 0x095C, "'omra"},
    {0x0950, 0x095D, "'omrha"}, {0x0950, 0x095E, "'omfa"}, {0x0950, 0x095F, "'omya"}, {0x0950, 0x0960, "'omr"},
    {0x0950, 0x0961, "'oml"}, {0x0950, 0x0962, "'oml"}, {0x0950, 0x0963, "'oml"}, {0x0950, 0x0964, "'om."},
    {0x0950, 0x0965, "'om."}, {0x0950, 0x0966, "'om0"}, {0x0950, 0x0967, "'om1"}, {0x0950, 0x0968, "'om2"},
    {0x0950, 0x0969, "'om3"}, {0x0950, 0x096A, "'om4"}, {0x0950, 0x096B, "'om5"}, {0x0950, 0x096C, "'om6"},
    {0x0950, 0x096D, "'om7"}, {0x0950, 0x096E, "'om8"}, {0x0950, 0x096F, "'om9"}, {0x0951, 0x0904, ""},
    {0x0951, 0x0905, "a"}, {0x0951, 0x0906, "a"}, {0x0951, 0x0907, "i"}, {0x0951, 0x0908, "i"},
    {0x0951, 0x0909, "u"}, {0x0951, 0x090A, "u"}, {0x0951, 0x090B, "r"}, {0x0951, 0x090C, "l"},
    {0x0951, 0x090D, "e"}, {0x0951, 0x090E, "e"}, {0x0951, 0x090F, "e"}, {0x0951, 0x0910, "ai"},
    {0x0951, 0x0911, "o"}, {0x0951, 0x0912, "o"}, {0x0951, 0x0913, "o"}, {0x0951, 0x0914, "au"},
    {0x0951, 0x0915, "ka"}, {0x0951, 0x0916, "kha"}, {0x0951, 0x0917, "ga"}, {0x0951, 0x0918, "gha"},
    {0x0951, 0x0919, "na"}, {0x0951, 0x091A, "ca"}, {0x0951, 0x091B, "cha"}, {0x0951, 0x091C, "ja"},
    {0x0951, 0x091D, "jha"}, {0x0951, 0x091E, "na"}, {0x0951, 0x091F, "ta"}, {0x0951, 0x0920, "tha"},
    {0x0951, 0x0921, "da"}, {0x0951, 0x0922, "dha"}, {0x0951, 0x0923, "na"}, {0x0951, 0x0924, "ta"},
    {0x0951, 0x0925, "tha"}, {0x0951, 0x0926, "da"}, {0x0951, 0x0927, "dha"}, {0x0951, 0x0928, "na"},
    {0x0951, 0x0929, "na"}, {0x0951, 0x092A, "pa"}, {0x0951, 0x092B, "pha"}, {0x0951, 0x092C, "ba"},
    {0x0951, 0x092D, "bha"}, {0x0951, 0x092E, "ma"}, {0x0951, 0x092F, "ya"}, {0x0951, 0x0930, "ra"},
    {0x0951, 0x0931, "ra"}, {0x0951, 0x0932, "la"}, {0x0951, 0x0933, "la"}, {0x0951, 0x0934, "la"},
    {0x0951, 0x0935, "va"}, {0x0951, 0x0936, "sa"}, {0x0951, 0x0937, "sa"}, {0x0951, 0x0938, "sa"},
    {0x0951, 0x0939, "ha"}, {0x0951, 0x0950, "'om"}, {0x0951, 0x0958, "qa"}, {0x0951, 0x0959, "kha"},
    {0x0951, 0x095A, "ga"}, {0x0951, 0x095B, "za"}, {0x0951, 0x095C, "ra"}, {0x0951, 0x095D, "rha"},
    {0x0951, 0x095E, "fa"}, {0x0951, 0x095F, "ya"}, {0x0951, 0x0960, "r"}, {0x0951, 0x0961, "l"},
    {0x0951, 0x0966, "0"}, {0x0951, 0x0967, "1"}, {0x0951, 0x0968, "2"}, {0x0951, 0x0969, "3"},
    {0x0951, 0x096A, "4"}, {0x0951, 0x096B, "5"}, {0x0951, 0x096C, "6"}, {0x0951, 0x096D, "7"},
    {0x0951, 0x096E, "8"}, {0x0951, 0x096F, "9"}, {0x0952, 0x0904, ""}, {0x0952, 0x0905, "a"},
    {0x0952, 0x0906, "a"}, {0x0952, 0x0907, "i"}, {0x0952, 0x0908, "i"}, {0x0952, 0x0909, "u"},
    {0x0952, 0x090A, "u"}, {0x0952, 0x090B, "r"}, {0x0952, 0x090C, "l"}, {0x0952, 0x090D, "e"},
    {0x0952, 0x090E, "e"}, {0x0952, 0x090F, "e"}, {0x0952, 0x0910, "ai"}, {0x0952, 0x0911, "o"},
    {0x0952, 0x0912, "o"}, {0x0952, 0x0913, "o"}, {0x0952, 0x0914, "au"}, {0x0952, 0x0915, "ka"},
    {0x0952, 0x0916, "kha"}, {0x0952, 0x0917, "ga"}, {0x0952, 0x0918, "gha"}, {0x0952, 0x0919, "na"},
    {0x0952, 0x091A, "ca"}, {0x0952, 0x091B, "cha"}, {0x0952, 0x091C, "ja"}, {0x0952, 0x091D, "jha"},
    {0x0952, 0x091E, "na"}, {0x0952, 0x091F, "ta"}, {0x0952, 0x0920, "tha"}, {0x0952, 0x0921, "da"},
    {0x0952, 0x0922, "dha"}, {0x0952, 0x0923, "na"}, {0x0952, 0x0924, "ta"}, {0x0952, 0x0925, "tha"},
    {0x0952, 0x0926, "da"}, {0x0952, 0x0927, "dha"}, {0x0952, 0x0928, "na"}, {0x0952, 0x0929, "na"},
    {0x0952, 0x092A, "pa"}, {0x0952, 0x092B, "pha"}, {0x0952, 0x092C, "ba"}, {0x0952, 0x092D, "bha"},
    {0x0952, 0x092E, "ma"}, {0x0952, 0x092F, "ya"}, {0x0952, 0x0930, "ra"}, {0x0952, 0x0931, "ra"},
    {0x0952, 0x0932, "la"}, {0x0952, 0x0933, "la"}, {0x0952, 0x0934, "la"}, {0x0952, 0x0935, "va"},
    {0x0952, 0x0936, "sa"}, {0x0952, 0x0937, "sa"}, {0x0952, 0x0938, "sa"}, {0x0952, 0x0939, "ha"},
    {0x0952, 0x0950, "'om"}, {0x0952, 0x0958, "qa"}, {0x0952, 0x0959, "kha"}, {0x0952, 0x095A, "ga"},
    {0x0952, 0x095B, "za"}, {0x0952, 0x095C, "ra"}, {0x0952, 0x095D, "rha"}, {0x0952, 0x095E, "fa"},
    {0x0952, 0x095F, "ya"}, {0x0952, 0x0960, "r"}, {0x0952, 0x0961, "l"}, {0x0952, 0x0966, "0"},
    {0x0952, 0x0967, "1"}, {0x0952, 0x0968, "2"}, {0x0952, 0x0969, "3"}, {0x0952, 0x096A, "4"},
    {0x0952, 0x096B, "5"}, {0x0952, 0x096C, "6"}, {0x0952, 0x096D, "7"}, {0x0952, 0x096E, "8"},
    {0x0952, 0x096F, "9"}, {0x0953, 0x0904, ""}, {0x0953, 0x0905, "a"}, {0x0953, 0x0906, "a"},
    {0x0953, 0x0907, "i"}, {0x0953, 0x0908, "i"}, {0x0953, 0x0909, "u"}, {0x0953, 0x090A, "u"},
    {0x0953, 0x090B, "r"}, {0x0953, 0x090C, "l"}, {0x0953, 0x090D, "e"}, {0x0953, 0x090E, "e"},
    {0x0953, 0x090F, "e"}, {0x0953, 0x0910, "ai"}, {0x0953, 0x0911, "o"}, {0x0953, 0x0912, "o"},
    {0x0953, 0x0913, "o"}, {0x0953, 0x0914, "au"}, {0x0953, 0x0915, "ka"}, {0x0953, 0x0916, "kha"},
    {0x0953, 0x0917, "ga"}, {0x0953, 0x0918, "gha"}, {0x0953, 0x0919, "na"}, {0x0953, 0x091A, "ca"},
    {0x0953, 0x091B, "cha"}, {0x0953, 0x091C, "ja"}, {0x0953, 0x091D, "jha"}, {0x0953, 0x091E, "na"},
    {0x0953, 0x091F, "ta"}, {0x0953, 0x0920, "tha"}, {0x0953, 0x0921, "da"}, {0x0953, 0x0922, "dha"},
    {0x0953, 0x0923, "na"}, {0x0953, 0x0924, "ta"}, {0x0953, 0x0925, "tha"}, {0x0953, 0x0926, "da"},
    {0x0953, 0x0927, "dha"}, {0x0953, 0x0928, "na"}, {0x0953, 0x0929, "na"}, {0x0953, 0x092A, "pa"},
    {0x0953, 0x092B, "pha"}, {0x0953, 0x092C, "ba"}, {0x0953, 0x092D, "bha"}, {0x0953, 0x092E, "ma"},
    {0x0953, 0x092F, "ya"}, {0x0953, 0x0930, "ra"}, {0x0953, 0x0931, "ra"}, {0x0953, 0x0932, "la"},
    {0x0953, 0x0933, "la"}, {0x0953, 0x0934, "la"}, {0x0953, 0x0935, "va"}, {0x0953, 0x0936, "sa"},
    {0x0953, 0x0937, "sa"}, {0x0953, 0x0938, "sa"}, {0x0953, 0x0939, "ha"}, {0x0953, 0x0950, "'om"},
    {0x0953, 0x0958, "qa"}, {0x0953, 0x0959, "kha"}, {0x0953, 0x095A, "ga"}, {0x0953, 0x095B, "za"},
    {0x0953, 0x095C, "ra"}, {0x0953, 0x095D, "rha"}, {0x0953, 0x095E, "fa"}, {0x0953, 0x095F, "ya"},
    {0x0953, 0x0960, "r"}, {0x0953, 0x0961, "l"}, {0x0953, 0x0966, "0"}, {0x0953, 0x0967, "1"},
    {0x0953, 0x0968, "2"}, {0x0953, 0x0969, "3"}, {0x0953, 0x096A, "4"}, {0x0953, 0x096B, "5"},
    {0x0953, 0x096C, "6"}, {0x0953, 0x096D, "7"}, {0x0953, 0x096E, "8"}, {0x0953, 0x096F, "9"},
    {0x0954, 0x0904, ""}, {0x0954, 0x0905, "a"}, {0x0954, 0x0906, "a"}, {0x0954, 0x0907, "i"},
    {0x0954, 0x0908, "i"}, {0x0954, 0x0909, "u"}, {0x0954, 0x090A, "u"}, {0x0954, 0x090B, "r"},
    {0x0954, 0x090C, "l"}, {0x0954, 0x090D, "e"}, {0x0954, 0x090E, "e"}, {0x0954, 0x090F, "e"},
    {0x0954, 0x0910, "ai"}, {0x0954, 0x0911, "o"}, {0x0954, 0x0912, "o"}, {0x0954, 0x0913, "o"},
    {0x0954, 0x0914, "au"}, {0x0954, 0x0915, "ka"}, {0x0954, 0x0916, "kha"}, {0x0954, 0x0917, "ga"},
    {0x0954, 0x0918, "gha"}, {0x0954, 0x0919, "na"}, {0x0954, 0x091A, "ca"}, {0x0954, 0x091B, "cha"},
    {0x0954, 0x091C, "ja"}, {0x0954, 0x091D, "jha"}, {0x0954, 0x091E, "na"}, {0x0954, 0x091F, "ta"},
    {0x0954, 0x0920, "tha"}, {0x0954, 0x0921, "da"}, {0x0954, 0x0922, "dha"}, {0x0954, 0x0923, "na"},
    {0x0954, 0x0924, "ta"}, {0x0954, 0x0925, "tha"}, {0x0954, 0x0926, "da"}, {0x0954, 0x0927, "dha"},
    {0x0954, 0x0928, "na"}, {0x0954, 0x0929, "na"}, {0x0954, 0x092A, "pa"}, {0x0954, 0x092B, "pha"},
    {0x0954, 0x092C, "ba"}, {0x0954, 0x092D, "bha"}, {0x0954, 0x092E, "ma"}, {0x0954, 0x092F, "ya"},
    {0x0954, 0x0930, "ra"}, {0x0954, 0x0931, "ra"}, {0x0954, 0x0932, "la"}, {0x0954, 0x0933, "la"},
    {0x0954, 0x0934, "la"}, {0x0954, 0x0935, "va"}, {0x0954, 0x0936, "sa"}, {0x0954, 0x0937, "sa"},
    {0x0954, 0x0938, "sa"}, {0x0954, 0x0939, "ha"}, {0x0954, 0x0950, "'om"}, {0x0954, 0x0958, "qa"},
    {0x0954, 0x0959, "kha"}, {0x0954, 0x095A, "ga"}, {0x0954, 0x095B, "za"}, {0x0954, 0x095C, "ra"},
    {0x0954, 0x095D, "rha"}, {0x0954, 0x095E, "fa"}, {0x0954, 0x095F, "ya"}, {0x0954, 0x0960, "r"},
    {0x0954, 0x0961, "l"}, {0x0954, 0x0966, "0"}, {0x0954, 0x0967, "1"}, {0x0954, 0x0968, "2"},
    {0x0954, 0x0969, "3"}, {0x0954, 0x096A, "4"}, {0x0954, 0x096B, "5"}, {0x0954, 0x096C, "6"},
    {0x0954, 0x096D, "7"}, {0x0954, 0x096E, "8"}, {0x0954, 0x096F, "9"}, {0x0958, 0x0950, "qa'om"},
    {0x0958, 0x0964, "qa."}, {0x0958, 0x0965, "qa."}, {0x0959, 0x0950, "kha'om"}, {0x0959, 0x0964, "kha."},
    {0x0959, 0x0965, "kha."}, {0x095A, 0x0950, "ga'om"}, {0x095A, 0x0964, "ga."}, {0x095A, 0x0965, "ga."},
    {0x095B, 0x0950, "za'om"}, {0x095B, 0x0964, "za."}, {0x095B, 0x0965, "za."}, {0x095C, 0x0950, "ra'om"},
    {0x095C, 0x0964, "ra."}, {0x095C, 0x0965, "ra."}, {0x095D, 0x0950, "rha'om"}, {0x095D, 0x0964, "rha."},
    {0x095D, 0x0965, "rha."}, {0x095E, 0x0950, "fa'om"}, {0x095E, 0x0964, "fa."}, {0x095E, 0x0965, "fa."},
    {0x095F, 0x0950, "ya'om"}, {0x095F, 0x0964, "ya."}, {0x095F, 0x0965, "ya."}, {0x0960, 0x0901, "rm"},
    {0x0960, 0x0902, "rm"}, {0x0960, 0x0903, "rh"}, {0x0960, 0x0950, "r'om"}, {0x0960, 0x0951, "r"},
    {0x0960, 0x0952, "r"}, {0x0960, 0x0953, "r"}, {0x0960, 0x0954, "r"}, {0x0960, 0x0964, "r."},
    {0x0960, 0x0965, "r."}, {0x0961, 0x0901, "lm"}, {0x0961, 0x0902, "lm"}, {0x0961, 0x0903, "lh"},
    {0x0961, 0x0950, "l'om"}, {0x0961, 0x0951, "l"}, {0x0961, 0x0952, "l"}, {0x0961, 0x0953, "l"},
    {0x0961, 0x0954, "l"}, {0x0961, 0x0964, "l."}, {0x0961, 0x0965, "l."}, {0x0964, 0x0904, "."},
    {0x0964, 0x0905, ".a"}, {0x0964, 0x0906, ".a"}, {0x0964, 0x0907, ".i"}, {0x0964, 0x0908, ".i"},
    {0x0964, 0x0909, ".u"}, {0x0964, 0x090A, ".u"}, {0x0964, 0x090B, ".r"}, {0x0964, 0x090C, ".l"},
    {0x0964, 0x090D, ".e"}, {0x0964, 0x090E, ".e"}, {0x0964, 0x090F, ".e"}, {0x0964, 0x0910, ".ai"},
    {0x0964, 0x0911, ".o"}, {0x0964, 0x0912, ".o"}, {0x0964, 0x0913, ".o"}, {0x0964, 0x0914, ".au"},
    {0x0964, 0x0915, ".ka"}, {0x0964, 0x0916, ".kha"}, {0x0964, 0x0917, ".ga"}, {0x0964, 0x0918, ".gha"},
    {0x0964, 0x0919, ".na"}, {0x0964, 0x091A, ".ca"}, {0x0964, 0x091B, ".cha"}, {0x0964, 0x091C, ".ja"},
    {0x0964, 0x091D, ".jha"}, {0x0964, 0x091E, ".na"}, {0x0964, 0x091F, ".ta"}, {0x0964, 0x0920, ".tha"},
    {0x0964, 0x0921, ".da"}, {0x0964, 0x0922, ".dha"}, {0x0964, 0x0923, ".na"}, {0x0964, 0x0924, ".ta"},
    {0x0964, 0x0925, ".tha"}, {0x0964, 0x0926, ".da"}, {0x0964, 0x0927, ".dha"}, {0x0964, 0x0928, ".na"},
    {0x0964, 0x0929, ".na"}, {0x0964, 0x092A, ".pa"}, {0x0964, 0x092B, ".pha"}, {0x0964, 0x092C, ".ba"},
    {0x0964, 0x092D, ".bha"}, {0x0964, 0x092E, ".ma"}, {0x0964, 0x092F, ".ya"}, {0x0964, 0x0930, ".ra"},
    {0x0964, 0x0931, ".ra"}, {0x0964, 0x0932, ".la"}, {0x0964, 0x0933, ".la"}, {0x0964, 0x0934, ".la"},
    {0x0964, 0x0935, ".va"}, {0x0964, 0x0936, ".sa"}, {0x0964, 0x0937, ".sa"}, {0x0964, 0x0938, ".sa"},
    {0x0964, 0x0939, ".ha"}, {0x0964, 0x0950, ".'om"}, {0x0964, 0x0958, ".qa"}, {0x0964, 0x0959, ".kha"},
    {0x0964, 0x095A, ".ga"}, {0x0964, 0x095B, ".za"}, {0x0964, 0x095C, ".ra"}, {0x0964, 0x095D, ".rha"},
    {0x0964, 0x095E, ".fa"}, {0x0964, 0x095F, ".ya"}, {0x0964, 0x0960, ".r"}, {0x0964, 0x0961, ".l"},
    {0x0964, 0x0966, ".0"}, {0x0964, 0x0967, ".1"}, {0x0964, 0x0968, ".2"}, {0x0964, 0x0969, ".3"},
    {0x0964, 0x096A, ".4"}, {0x0964, 0x096B, ".5"}, {0x0964, 0x096C, ".6"}, {0x0964, 0x096D, ".7"},
    {0x0964, 0x096E, ".8"}, {0x0964, 0x096F, ".9"}, {0x0965, 0x0904, "."}, {0x0965, 0x0905, ".a"},
    {0x0965, 0x0906, ".a"}, {0x0965, 0x0907, ".i"}, {0x0965, 0x0908, ".i"}, {0x0965, 0x0909, ".u"},
    {0x0965, 0x090A, ".u"}, {0x0965, 0x090B, ".r"}, {0x0965, 0x090C, ".l"}, {0x0965, 0x090D, ".e"},
    {0x0965, 0x090E, ".e"}, {0x0965, 0x090F, ".e"}, {0x0965, 0x0910, ".ai"}, {0x0965, 0x0911, ".o"},
    {0x0965, 0x0912, ".o"}, {0x0965, 0x0913, ".o"}, {0x0965, 0x0914, ".au"}, {0x0965, 0x0915, ".ka"},
    {0x0965, 0x0916, ".kha"}, {0x0965, 0x0917, ".ga"}, {0x0965, 0x0918, ".gha"}, {0x0965, 0x0919, ".na"},
    {0x0965, 0x091A, ".ca"}, {0x0965, 0x091B, ".cha"}, {0x0965, 0x091C, ".ja"}, {0x0965, 0x091D, ".jha"},
    {0x0965, 0x091E, ".na"}, {0x0965, 0x091F, ".ta"}, {0x0965, 0x0920, ".tha"}, {0x0965, 0x0921, ".da"},
    {0x0965, 0x0922, ".dha"}, {0x0965, 0x0923, ".na"}, {0x0965, 0x0924, ".ta"}, {0x0965, 0x0925, ".tha"},
    {0x0965, 0x0926, ".da"}, {0x0965, 0x0927, ".dha"}, {0x0965, 0x0928, ".na"}, {0x0965, 0x0929, ".na"},
    {0x0965, 0x092A, ".pa"}, {0x0965, 0x092B, ".pha"}, {0x0965, 0x092C, ".ba"}, {0x0965, 0x092D, ".bha"},
    {0x0965, 0x092E, ".ma"}, {0x0965, 0x092F, ".ya"}, {0x0965, 0x0930, ".ra"}, {0x0965, 0x0931, ".ra"},
    {0x0965, 0x0932, ".la"}, {0x0965, 0x0933, ".la"}, {0x0965, 0x0934, ".la"}, {0x0965, 0x0935, ".va"},
    {0x0965, 0x0936, ".sa"}, {0x0965, 0x0937, ".sa"}, {0x0965, 0x0938, ".sa"}, {0x0965, 0x0939, ".ha"},
    {0x0965, 0x0950, ".'om"}, {0x0965, 0x0958, ".qa"}, {0x0965, 0x0959, ".kha"}, {0x0965, 0x095A, ".ga"},
    {0x0965, 0x095B, ".za"}, {0x0965, 0x095C, ".ra"}, {0x0965, 0x095D, ".rha"}, {0x0965, 0x095E, ".fa"},
    {0x0965, 0x095F, ".ya"}, {0x0965, 0x0960, ".r"}, {0x0965, 0x0961, ".l"}, {0x0965, 0x0966, ".0"},
    {0x0965, 0x0967, ".1"}, {0x0965, 0x0968, ".2"}, {0x0965, 0x0969, ".3"}, {0x0965, 0x096A, ".4"},
    {0x0965, 0x096B, ".5"}, {0x0965, 0x096C, ".6"}, {0x0965, 0x096D, ".7"}, {0x0965, 0x096E, ".8"},
    {0x0965, 0x096F, ".9"}, {0x0966, 0x0950, "0'om"}, {0x0966, 0x0964, "0."}, {0x0966, 0x0965, "0."},
    {0x0967, 0x0950, "1'om"}, {0x0967, 0x0964, "1."}, {0x0967, 0x0965, "1."}, {0x0968, 0x0950, "2'om"},
    {0x0968, 0x0964, "2."}, {0x0968, 0x0965, "2."}, {0x0969, 0x0950, "3'om"}, {0x0969, 0x0964, "3."},
    {0x0969, 0x0965, "3."}, {0x096A, 0x0950, "4'om"}, {0x096A, 0x0964, "4."}, {0x096A, 0x0965, "4."},
    {0x096B, 0x0950, "5'om"}, {0x096B, 0x0964, "5."}, {0x096B, 0x0965, "5."}, {0x096C, 0x0950, "6'om"},
    {0x096C, 0x0964, "6."}, {0x096C, 0x0965, "6."}, {0x096D, 0x0950, "7'om"}, {0x096D, 0x0964, "7."},
    {0x096D, 0x0965, "7."}, {0x096E, 0x0950, "8'om"}, {0x096E, 0x0964, "8."}, {0x096E, 0x0965, "8."},
    {0x096F, 0x0950, "9'om"}, {0x096F, 0x0964, "9."}, {0x096F, 0x0965, "9."}, {0x0981, 0x0985, "ma"},
    {0x0981, 0x0986, "ma"}, {0x0981, 0x0987, "mi"}, {0x0981, 0x0988, "mi"}, {0x0981, 0x0989, "mu"},
    {0x0981, 0x098A, "mu"}, {0x0981, 0x098B, "mr"}, {0x0981, 0x098C, "ml"}, {0x0981, 0x098F, "me"},
    {0x0981, 0x0990, "mai"}, {0x0981, 0x0993, "mo"}, {0x0981, 0x0994, "mau"}, {0x0981, 0x0995, "mka"},
    {0x0981, 0x0996, "mkha"}, {0x0981, 0x0997, "mga"}, {0x0981, 0x0998, "mgha"}, {0x0981, 0x0999, "mna"},
    {0x0981, 0x099A, "mca"}, {0x0981, 0x099B, "mcha"}, {0x0981, 0x099C, "mja"}, {0x0981, 0x099D, "mjha"},
    {0x0981, 0x099E, "mna"}, {0x0981, 0x099F, "mta"}, {0x0981, 0x09A0, "mtha"}, {0x0981, 0x09A1, "mda"},
    {0x0981, 0x09A2, "mdha"}, {0x0981, 0x09A3, "mna"}, {0x0981, 0x09A4, "mta"}, {0x0981, 0x09A5, "mtha"},
    {0x0981, 0x09A6, "mda"}, {0x0981, 0x09A7, "mdha"}, {0x0981, 0x09A8, "mna"}, {0x0981, 0x09AA, "mpa"},
    {0x0981, 0x09AB, "mpha"}, {0x0981, 0x09AC, "mba"}, {0x0981, 0x09AD, "mbha"}, {0x0981, 0x09AE, "mma"},
    {0x0981, 0x09AF, "mya"}, {0x0981, 0x09B0, "mra"}, {0x0981, 0x09B2, "mla"}, {0x0981, 0x09B6, "msa"},
    {0x0981, 0x09B7, "msa"}, {0x0981, 0x09B8, "msa"}, {0x0981, 0x09B9, "mha"}, {0x0981, 0x09BD, "m"},
    {0x0981, 0x09CE, "mt"}, {0x0981, 0x09DC, "mra"}, {0x0981, 0x09DD, "mrha"}, {0x0981, 0x09DF, "mya"},
    {0x0981, 0x09E0, "mr"}, {0x0981, 0x09E1, "ml"}, {0x0981, 0x09E6, "m0"}, {0x0981, 0x09E7, "m1"},
    {0x0981, 0x09E8, "m2"}, {0x0981, 0x09E9, "m3"}, {0x0981, 0x09EA, "m4"}, {0x0981, 0x09EB, "m5"},
    {0x0981, 0x09EC, "m6"}, {0x0981, 0x09ED, "m7"}, {0x0981, 0x09EE, "m8"}, {0x0981, 0x09EF, "m9"},
    {0x0981, 0x09F0, "mra"}, {0x0981, 0x09F1, "mra"}, {0x0981, 0x09F2, "m"}, {0x0981, 0x09F3, "m"},
    {0x0981, 0x09F4, "m"}, {0x0981, 0x09F5, "m"}, {0x0981, 0x09F6, "m"}, {0x0981, 0x09F7, "m"},
    {0x0981, 0x09F8, "m"}, {0x0981, 0x09F9, "m"}, {0x0981, 0x09FA, "m"}, {0x0982, 0x0985, "ma"},
    {0x0982, 0x0986, "ma"}, {0x0982, 0x0987, "mi"}, {0x0982, 0x0988, "mi"}, {0x0982, 0x0989, "mu"},
    {0x0982, 0x098A, "mu"}, {0x0982, 0x098B, "mr"}, {0x0982, 0x098C, "ml"}, {0x0982, 0x098F, "me"},
    {0x0982, 0x0990, "mai"}, {0x0982, 0x0993, "mo"}, {0x0982, 0x0994, "mau"}, {0x0982, 0x0995, "nka"},
    {0x0982, 0x0996, "nkha"}, {0x0982, 0x0997, "nga"}, {0x0982, 0x0998, "ngha"}, {0x0982, 0x0999, "nna"},
    {0x0982, 0x099A, "nca"}, {0x0982, 0x099B, "ncha"}, {0x0982, 0x099C, "nja"}, {0x0982, 0x099D, "njha"},
    {0x0982, 0x099E, "nna"}, {0x0982, 0x099F, "nta"}, {0x0982, 0x09A0, "ntha"}, {0x0982, 0x09A1, "nda"},
    {0x0982, 0x09A2, "ndha"}, {0x0982, 0x09A3, "nna"}, {0x0982, 0x09A4, "nta"}, {0x0982, 0x09A5, "ntha"},
    {0x0982, 0x09A6, "nda"}, {0x0982, 0x09A7, "ndha"}, {0x0982, 0x09A8, "nna"}, {0x0982, 0x09AA, "mpa"},
    {0x0982, 0x09AB, "mpha"}, {0x0982, 0x09AC, "mba"}, {0x0982, 0x09AD, "mbha"}, {0x0982, 0x09AE, "mma"},
    {0x0982, 0x09AF, "nya"}, {0x0982, 0x09B0, "nra"}, {0x0982, 0x09B2, "nla"}, {0x0982, 0x09B6, "nsa"},
    {0x0982, 0x09B7, "nsa"}, {0x0982, 0x09B8, "nsa"}, {0x0982, 0x09B9, "nha"}, {0x0982, 0x09BD, "m"},
    {0x0982, 0x09CE, "mt"}, {0x0982, 0x09DC, "nra"}, {0x0982, 0x09DD, "nrha"}, {0x0982, 0x09DF, "nya"},
    {0x0982, 0x09E0, "mr"}, {0x0982, 0x09E1, "ml"}, {0x0982, 0x09E6, "m0"}, {0x0982, 0x09E7, "m1"},
    {0x0982, 0x09E8, "m2"}, {0x0982, 0x09E9, "m3"}, {0x0982, 0x09EA, "m4"}, {0x0982, 0x09EB, "m5"},
    {0x0982, 0x09EC, "m6"}, {0x0982, 0x09ED, "m7"}, {0x0982, 0x09EE, "m8"}, {0x0982, 0x09EF, "m9"},
    {0x0982, 0x09F0, "mra"}, {0x0982, 0x09F1, "mra"}, {0x0982, 0x09F2, "m"}, {0x0982, 0x09F3, "m"},
    {0x0982, 0x09F4, "m"}, {0x0982, 0x09F5, "m"}, {0x0982, 0x09F6, "m"}, {0x0982, 0x09F7, "m"},
    {0x0982, 0x09F8, "m"}, {0x0982, 0x09F9, "m"}, {0x0982, 0x09FA, "m"}, {0x0983, 0x0985, "ha"},
    {0x0983, 0x0986, "ha"}, {0x0983, 0x0987, "hi"}, {0x0983, 0x0988, "hi"}, {0x0983, 0x0989, "hu"},
    {0x0983, 0x098A, "hu"}, {0x0983, 0x098B, "hr"}, {0x0983, 0x098C, "hl"}, {0x0983, 0x098F, "he"},
    {0x0983, 0x0990, "hai"}, {0x0983, 0x0993, "ho"}, {0x0983, 0x0994, "hau"}, {0x0983, 0x0995, "hka"},
    {0x0983, 0x0996, "hkha"}, {0x0983, 0x0997, "hga"}, {0x0983, 0x0998, "hgha"}, {0x0983, 0x0999, "hna"},
    {0x0983, 0x099A, "hca"}, {0x0983, 0x099B, "hcha"}, {0x0983, 0x099C, "hja"}, {0x0983, 0x099D, "hjha"},
    {0x0983, 0x099E, "hna"}, {0x0983, 0x099F, "hta"}, {0x0983, 0x09A0, "htha"}, {0x0983, 0x09A1, "hda"},
    {0x0983, 0x09A2, "hdha"}, {0x0983, 0x09A3, "hna"}, {0x0983, 0x09A4, "hta"}, {0x0983, 0x09A5, "htha"},
    {0x0983, 0x09A6, "hda"}, {0x0983, 0x09A7, "hdha"}, {0x0983, 0x09A8, "hna"}, {0x0983, 0x09AA, "hpa"},
    {0x0983, 0x09AB, "hpha"}, {0x0983, 0x09AC, "hba"}, {0x0983, 0x09AD, "hbha"}, {0x0983, 0x09AE, "hma"},
    {0x0983, 0x09AF, "hya"}, {0x0983, 0x09B0, "hra"}, {0x0983, 0x09B2, "hla"}, {0x0983, 0x09B6, "hsa"},
    {0x0983, 0x09B7, "hsa"}, {0x0983, 0x09B8, "hsa"}, {0x0983, 0x09B9, "hha"}, {0x0983, 0x09BD, "h"},
    {0x0983, 0x09CE, "ht"}, {0x0983, 0x09DC, "hra"}, {0x0983, 0x09DD, "hrha"}, {0x0983, 0x09DF, "hya"},
    {0x0983, 0x09E0, "hr"}, {0x0983, 0x09E1, "hl"}, {0x0983, 0x09E6, "h0"}, {0x0983, 0x09E7, "h1"},
    {0x0983, 0x09E8, "h2"}, {0x0983, 0x09E9, "h3"}, {0x0983, 0x09EA, "h4"}, {0x0983, 0x09EB, "h5"},
    {0x0983, 0x09EC, "h6"}, {0x0983, 0x09ED, "h7"}, {0x0983, 0x09EE, "h8"}, {0x0983, 0x09EF, "h9"},
    {0x0983, 0x09F0, "hra"}, {0x0983, 0x09F1, "hra"}, {0x0983, 0x09F2, "h"}, {0x0983, 0x09F3, "h"},
    {0x0983, 0x09F4, "h"}, {0x0983, 0x09F5, "h"}, {0x0983, 0x09F6, "h"}, {0x0983, 0x09F7, "h"},
    {0x0983, 0x09F8, "h"}, {0x0983, 0x09F9, "h"}, {0x0983, 0x09FA, "h"}, {0x0985, 0x0981, "am"},
    {0x0985, 0x0982, "am"}, {0x0985, 0x0983, "ah"}, {0x0985, 0x09D7, "a"}, {0x0986, 0x0981, "am"},
    {0x0986, 0x0982, "am"}, {0x0986, 0x0983, "ah"}, {0x0986, 0x09D7, "a"}, {0x0987, 0x0981, "im"},
    {0x0987, 0x0982, "im"}, {0x0987, 0x0983, "ih"}, {0x0987, 0x09D7, "i"}, {0x0988, 0x0981, "im"},
    {0x0988, 0x0982, "im"}, {0x0988, 0x0983, "ih"}, {0x0988, 0x09D7, "i"}, {0x0989, 0x0981, "um"},
    {0x0989, 0x0982, "um"}, {0x0989, 0x0983, "uh"}, {0x0989, 0x09D7, "u"}, {0x098A, 0x0981, "um"},
    {0x098A, 0x0982, "um"}, {0x098A, 0x0983, "uh"}, {0x098A, 0x09D7, "u"}, {0x098B, 0x0981, "rm"},
    {0x098B, 0x0982, "rm"}, {0x098B, 0x0983, "rh"}, {0x098B, 0x09D7, "r"}, {0x098C, 0x0981, "lm"},
    {0x098C, 0x0982, "lm"}, {0x098C, 0x0983, "lh"}, {0x098C, 0x09D7, "l"}, {0x098F, 0x0981, "em"},
    {0x098F, 0x0982, "em"}, {0x098F, 0x0983, "eh"}, {0x098F, 0x09D7, "e"}, {0x0990, 0x0981, "aim"},
    {0x0990, 0x0982, "aim"}, {0x0990, 0x0983, "aih"}, {0x0990, 0x09D7, "ai"}, {0x0993, 0x0981, "om"},
    {0x0993, 0x0982, "om"}, {0x0993, 0x0983, "oh"}, {0x0993, 0x09D7, "o"}, {0x0994, 0x0981, "aum"},
    {0x0994, 0x0982, "aum"}, {0x0994, 0x0983, "auh"}, {0x0994, 0x09D7, "au"}, {0x0995, 0x09BC, "qa"},
    {0x099C, 0x09BC, "za"}, {0x09A1, 0x09BC, "ra"}, {0x09A2, 0x09BC, "rha"}, {0x09AB, 0x09BC, "fa"},
    {0x09CE, 0x0981, "tm"}, {0x09CE, 0x0982, "tm"}, {0x09CE, 0x0983, "th"}, {0x09CE, 0x09D7, "t"},
    {0x09D7, 0x0985, "a"}, {0x09D7, 0x0986, "a"}, {0x09D7, 0x0987, "i"}, {0x09D7, 0x0988, "i"},
    {0x09D7, 0x0989, "u"}, {0x09D7, 0x098A, "u"}, {0x09D7, 0x098B, "r"}, {0x09D7, 0x098C, "l"},
    {0x09D7, 0x098F, "e"}, {0x09D7, 0x0990, "ai"}, {0x09D7, 0x0993, "o"}, {0x09D7, 0x0994, "au"},
    {0x09D7, 0x0995, "ka"}, {0x09D7, 0x0996, "kha"}, {0x09D7, 0x0997, "ga"}, {0x09D7, 0x0998, "gha"},
    {0x09D7, 0x0999, "na"}, {0x09D7, 0x099A, "ca"}, {0x09D7, 0x099B, "cha"}, {0x09D7, 0x099C, "ja"},
    {0x09D7, 0x099D, "jha"}, {0x09D7, 0x099E, "na"}, {0x09D7, 0x099F, "ta"}, {0x09D7, 0x09A0, "tha"},
    {0x09D7, 0x09A1, "da"}, {0x09D7, 0x09A2, "dha"}, {0x09D7, 0x09A3, "na"}, {0x09D7, 0x09A4, "ta"},
    {0x09D7, 0x09A5, "tha"}, {0x09D7, 0x09A6, "da"}, {0x09D7, 0x09A7, "dha"}, {0x09D7, 0x09A8, "na"},
    {0x09D7, 0x09AA, "pa"}, {0x09D7, 0x09AB, "pha"}, {0x09D7, 0x09AC, "ba"}, {0x09D7, 0x09AD, "bha"},
    {0x09D7, 0x09AE, "ma"}, {0x09D7, 0x09AF, "ya"}, {0x09D7, 0x09B0, "ra"}, {0x09D7, 0x09B2, "la"},
    {0x09D7, 0x09B6, "sa"}, {0x09D7, 0x09B7, "sa"}, {0x09D7, 0x09B8, "sa"}, {0x09D7, 0x09B9, "ha"},
    {0x09D7, 0x09CE, "t"}, {0x09D7, 0x09DC, "ra"}, {0x09D7, 0x09DD, "rha"}, {0x09D7, 0x09DF, "ya"},
    {0x09D7, 0x09E0, "r"}, {0x09D7, 0x09E1, "l"}, {0x09D7, 0x09E6, "0"}, {0x09D7, 0x09E7, "1"},
    {0x09D7, 0x09E8, "2"}, {0x09D7, 0x09E9, "3"}, {0x09D7, 0x09EA, "4"}, {0x09D7, 0x09EB, "5"},
    {0x09D7, 0x09EC, "6"}, {0x09D7, 0x09ED, "7"}, {0x09D7, 0x09EE, "8"}, {0x09D7, 0x09EF, "9"},
    {0x09D7, 0x09F0, "ra"}, {0x09D7, 0x09F1, "ra"}, {0x09D7, 0x09F2, ""}, {0x09D7, 0x09F3, ""},
    {0x09D7, 0x09F4, ""}, {0x09D7, 0x09F5, ""}, {0x09D7, 0x09F6, ""}, {0x09D7, 0x09F7, ""},
    {0x09D7, 0x09F8, ""}, {0x09D7, 0x09F9, ""}, {0x09D7, 0x09FA, ""}, {0x09E0, 0x0981, "rm"},
    {0x09E0, 0x0982, "rm"}, {0x09E0, 0x0983, "rh"}, {0x09E0, 0x09D7, "r"}, {0x09E1, 0x0981, "lm"},
    {0x09E1, 0x0982, "lm"}, {0x09E1, 0x0983, "lh"}, {0x09E1, 0x09D7, "l"}, {0x09F0, 0x09BE, "raa"},
    {0x09F0, 0x09BF, "rai"}, {0x09F0, 0x09C0, "rai"}, {0x09F0, 0x09C1, "rau"}, {0x09F0, 0x09C2, "rau"},
    {0x09F0, 0x09C3, "rar"}, {0x09F0, 0x09C4, "rar"}, {0x09F0, 0x09C7, "rae"}, {0x09F0, 0x09C8, "raai"},
    {0x09F0, 0x09CB, "rao"}, {0x09F0, 0x09CC, "raau"}, {0x09F0, 0x09E2, "ral"}, {0x09F0, 0x09E3, "ral"},
    {0x09F1, 0x09BE, "raa"}, {0x09F1, 0x09BF, "rai"}, {0x09F1, 0x09C0, "rai"}, {0x09F1, 0x09C1, "rau"},
    {0x09F1, 0x09C2, "rau"}, {0x09F1, 0x09C3, "rar"}, {0x09F1, 0x09C4, "rar"}, {0x09F1, 0x09C7, "rae"},
    {0x09F1, 0x09C8, "raai"}, {0x09F1, 0x09CB, "rao"}, {0x09F1, 0x09CC, "raau"}, {0x09F1, 0x09E2, "ral"},
    {0x09F1, 0x09E3, "ral"}, {0x0A01, 0x0A05, "ma"}, {0x0A01, 0x0A06, "ma"}, {0x0A01, 0x0A07, "mi"},
    {0x0A01, 0x0A08, "mi"}, {0x0A01, 0x0A09, "mu"}, {0x0A01, 0x0A0A, "mu"}, {0x0A01, 0x0A0F, "me"},
    {0x0A01, 0x0A10, "mai"}, {0x0A01, 0x0A13, "mo"}, {0x0A01, 0x0A14, "mau"}, {0x0A01, 0x0A15, "mka"},
    {0x0A01, 0x0A16, "mkha"}, {0x0A01, 0x0A17, "mga"}, {0x0A01, 0x0A18, "mgha"}, {0x0A01, 0x0A19, "mna"},
    {0x0A01, 0x0A1A, "mca"}, {0x0A01, 0x0A1B, "mcha"}, {0x0A01, 0x0A1C, "mja"}, {0x0A01, 0x0A1D, "mjha"},
    {0x0A01, 0x0A1E, "mna"}, {0x0A01, 0x0A1F, "mta"}, {0x0A01, 0x0A20, "mtha"}, {0x0A01, 0x0A21, "mda"},
    {0x0A01, 0x0A22, "mdha"}, {0x0A01, 0x0A23, "mna"}, {0x0A01, 0x0A24, "mta"}, {0x0A01, 0x0A25, "mtha"},
    {0x0A01, 0x0A26, "mda"}, {0x0A01, 0x0A27, "mdha"}, {0x0A01, 0x0A28, "mna"}, {0x0A01, 0x0A2A, "mpa"},
    {0x0A01, 0x0A2B, "mpha"}, {0x0A01, 0x0A2C, "mba"}, {0x0A01, 0x0A2D, "mbha"}, {0x0A01, 0x0A2E, "mma"},
    {0x0A01, 0x0A2F, "mya"}, {0x0A01, 0x0A30, "mra"}, {0x0A01, 0x0A32, "mla"}, {0x0A01, 0x0A33, "mla"},
    {0x0A01, 0x0A35, "mva"}, {0x0A01, 0x0A36, "msa"}, {0x0A01, 0x0A38, "msa"}, {0x0A01, 0x0A39, "mha"},
    {0x0A01, 0x0A59, "mkha"}, {0x0A01, 0x0A5A, "mga"}, {0x0A01, 0x0A5B, "mza"}, {0x0A01, 0x0A5C, "mra"},
    {0x0A01, 0x0A5E, "mfa"}, {0x0A01, 0x0A66, "m0"}, {0x0A01, 0x0A67, "m1"}, {0x0A01, 0x0A68, "m2"},
    {0x0A01, 0x0A69, "m3"}, {0x0A01, 0x0A6A, "m4"}, {0x0A01, 0x0A6B, "m5"}, {0x0A01, 0x0A6C, "m6"},
    {0x0A01, 0x0A6D, "m7"}, {0x0A01, 0x0A6E, "m8"}, {0x0A01, 0x0A6F, "m9"}, {0x0A01, 0x0A72, "m"},
    {0x0A01, 0x0A73, "m"}, {0x0A01, 0x0A74, "m"}, {0x0A02, 0x0A05, "ma"}, {0x0A02, 0x0A06, "ma"},
    {0x0A02, 0x0A07, "mi"}, {0x0A02, 0x0A08, "mi"}, {0x0A02, 0x0A09, "mu"}, {0x0A02, 0x0A0A, "mu"},
    {0x0A02, 0x0A0F, "me"}, {0x0A02, 0x0A10, "mai"}, {0x0A02, 0x0A13, "mo"}, {0x0A02, 0x0A14, "mau"},
    {0x0A02, 0x0A15, "nka"}, {0x0A02, 0x0A16, "nkha"}, {0x0A02, 0x0A17, "nga"}, {0x0A02, 0x0A18, "ngha"},
    {0x0A02, 0x0A19, "nna"}, {0x0A02, 0x0A1A, "nca"}, {0x0A02, 0x0A1B, "ncha"}, {0x0A02, 0x0A1C, "nja"},
    {0x0A02, 0x0A1D, "njha"}, {0x0A02, 0x0A1E, "nna"}, {0x0A02, 0x0A1F, "nta"}, {0x0A02, 0x0A20, "ntha"},
    {0x0A02, 0x0A21, "nda"}, {0x0A02, 0x0A22, "ndha"}, {0x0A02, 0x0A23, "nna"}, {0x0A02, 0x0A24, "nta"},
    {0x0A02, 0x0A25, "ntha"}, {0x0A02, 0x0A26, "nda"}, {0x0A02, 0x0A27, "ndha"}, {0x0A02, 0x0A28, "nna"},
    {0x0A02, 0x0A2A, "mpa"}, {0x0A02, 0x0A2B, "mpha"}, {0x0A02, 0x0A2C, "mba"}, {0x0A02, 0x0A2D, "mbha"},
    {0x0A02, 0x0A2E, "mma"}, {0x0A02, 0x0A2F, "nya"}, {0x0A02, 0x0A30, "nra"}, {0x0A02, 0x0A32, "nla"},
    {0x0A02, 0x0A33, "nla"}, {0x0A02, 0x0A35, "nva"}, {0x0A02, 0x0A36, "nsa"}, {0x0A02, 0x0A38, "nsa"},
    {0x0A02, 0x0A39, "nha"}, {0x0A02, 0x0A59, "nkha"}, {0x0A02, 0x0A5A, "nga"}, {0x0A02, 0x0A5B, "nza"},
    {0x0A02, 0x0A5C, "mra"}, {0x0A02, 0x0A5E, "mfa"}, {0x0A02, 0x0A66, "m0"}, {0x0A02, 0x0A67, "m1"},
    {0x0A02, 0x0A68, "m2"}, {0x0A02, 0x0A69, "m3"}, {0x0A02, 0x0A6A, "m4"}, {0x0A02, 0x0A6B, "m5"},
    {0x0A02, 0x0A6C, "m6"}, {0x0A02, 0x0A6D, "m7"}, {0x0A02, 0x0A6E, "m8"}, {0x0A02, 0x0A6F, "m9"},
    {0x0A02, 0x0A72, "m"}, {0x0A02, 0x0A73, "m"}, {0x0A02, 0x0A74, "m"}, {0x0A05, 0x0A01, "am"},
    {0x0A05, 0x0A02, "am"}, {0x0A05, 0x0A70, "a"}, {0x0A05, 0x0A71, "a"}, {0x0A06, 0x0A01, "am"},
    {0x0A06, 0x0A02, "am"}, {0x0A06, 0x0A70, "a"}, {0x0A06, 0x0A71, "a"}, {0x0A07, 0x0A01, "im"},
    {0x0A07, 0x0A02, "im"}, {0x0A07, 0x0A70, "i"}, {0x0A07, 0x0A71, "i"}, {0x0A08, 0x0A01, "im"},
    {0x0A08, 0x0A02, "im"}, {0x0A08, 0x0A70, "i"}, {0x0A08, 0x0A71, "i"}, {0x0A09, 0x0A01, "um"},
    {0x0A09, 0x0A02, "um"}, {0x0A09, 0x0A70, "u"}, {0x0A09, 0x0A71, "u"}, {0x0A0A, 0x0A01, "um"},
    {0x0A0A, 0x0A02, "um"}, {0x0A0A, 0x0A70, "u"}, {0x0A0A, 0x0A71, "u"}, {0x0A0F, 0x0A01, "em"},
    {0x0A0F, 0x0A02, "em"}, {0x0A0F, 0x0A70, "e"}, {0x0A0F, 0x0A71, "e"}, {0x0A10, 0x0A01, "aim"},
    {0x0A10, 0x0A02, "aim"}, {0x0A10, 0x0A70, "ai"}, {0x0A10, 0x0A71, "ai"}, {0x0A13, 0x0A01, "om"},
    {0x0A13, 0x0A02, "om"}, {0x0A13, 0x0A70, "o"}, {0x0A13, 0x0A71, "o"}, {0x0A14, 0x0A01, "aum"},
    {0x0A14, 0x0A02, "aum"}, {0x0A14, 0x0A70, "au"}, {0x0A14, 0x0A71, "au"}, {0x0A15, 0x0A3C, "qa"},
    {0x0A1C, 0x0A3C, "za"}, {0x0A21, 0x0A3C, "ra"}, {0x0A22, 0x0A3C, "rha"}, {0x0A2B, 0x0A3C, "fa"},
    {0x0A70, 0x0A05, "a"}, {0x0A70, 0x0A06, "a"}, {0x0A70, 0x0A07, "i"}, {0x0A70, 0x0A08, "i"},
    {0x0A70, 0x0A09, "u"}, {0x0A70, 0x0A0A, "u"}, {0x0A70, 0x0A0F, "e"}, {0x0A70, 0x0A10, "ai"},
    {0x0A70, 0x0A13, "o"}, {0x0A70, 0x0A14, "au"}, {0x0A70, 0x0A15, "ka"}, {0x0A70, 0x0A16, "kha"},
    {0x0A70, 0x0A17, "ga"}, {0x0A70, 0x0A18, "gha"}, {0x0A70, 0x0A19, "na"}, {0x0A70, 0x0A1A, "ca"},
    {0x0A70, 0x0A1B, "cha"}, {0x0A70, 0x0A1C, "ja"}, {0x0A70, 0x0A1D, "jha"}, {0x0A70, 0x0A1E, "na"},
    {0x0A70, 0x0A1F, "ta"}, {0x0A70, 0x0A20, "tha"}, {0x0A70, 0x0A21, "da"}, {0x0A70, 0x0A22, "dha"},
    {0x0A70, 0x0A23, "na"}, {0x0A70, 0x0A24, "ta"}, {0x0A70, 0x0A25, "tha"}, {0x0A70, 0x0A26, "da"},
    {0x0A70, 0x0A27, "dha"}, {0x0A70, 0x0A28, "na"}, {0x0A70, 0x0A2A, "pa"}, {0x0A70, 0x0A2B, "pha"},
    {0x0A70, 0x0A2C, "ba"}, {0x0A70, 0x0A2D, "bha"}, {0x0A70, 0x0A2E, "ma"}, {0x0A70, 0x0A2F, "ya"},
    {0x0A70, 0x0A30, "ra"}, {0x0A70, 0x0A32, "la"}, {0x0A70, 0x0A33, "la"}, {0x0A70, 0x0A35, "va"},
    {0x0A70, 0x0A36, "sa"}, {0x0A70, 0x0A38, "sa"}, {0x0A70, 0x0A39, "ha"}, {0x0A70, 0x0A59, "kha"},
    {0x0A70, 0x0A5A, "ga"}, {0x0A70, 0x0A5B, "za"}, {0x0A70, 0x0A5C, "ra"}, {0x0A70, 0x0A5E, "fa"},
    {0x0A70, 0x0A66, "0"}, {0x0A70, 0x0A67, "1"}, {0x0A70, 0x0A68, "2"}, {0x0A70, 0x0A69, "3"},
    {0x0A70, 0x0A6A, "4"}, {0x0A70, 0x0A6B, "5"}, {0x0A70, 0x0A6C, "6"}, {0x0A70, 0x0A6D, "7"},
    {0x0A70, 0x0A6E, "8"}, {0x0A70, 0x0A6F, "9"}, {0x0A70, 0x0A72, ""}, {0x0A70, 0x0A73, ""},
    {0x0A70, 0x0A74, ""}, {0x0A71, 0x0A05, "a"}, {0x0A71, 0x0A06, "a"}, {0x0A71, 0x0A07, "i"},
    {0x0A71, 0x0A08, "i"}, {0x0A71, 0x0A09, "u"}, {0x0A71, 0x0A0A, "u"}, {0x0A71, 0x0A0F, "e"},
    {0x0A71, 0x0A10, "ai"}, {0x0A71, 0x0A13, "o"}, {0x0A71, 0x0A14, "au"}, {0x0A71, 0x0A15, "ka"},
    {0x0A71, 0x0A16, "kha"}, {0x0A71, 0x0A17, "ga"}, {0x0A71, 0x0A18, "gha"}, {0x0A71, 0x0A19, "na"},
    {0x0A71, 0x0A1A, "ca"}, {0x0A71, 0x0A1B, "cha"}, {0x0A71, 0x0A1C, "ja"}, {0x0A71, 0x0A1D, "jha"},
    {0x0A71, 0x0A1E, "na"}, {0x0A71, 0x0A1F, "ta"}, {0x0A71, 0x0A20, "tha"}, {0x0A71, 0x0A21, "da"},
    {0x0A71, 0x0A22, "dha"}, {0x0A71, 0x0A23, "na"}, {0x0A71, 0x0A24, "ta"}, {0x0A71, 0x0A25, "tha"},
    {0x0A71, 0x0A26, "da"}, {0x0A71, 0x0A27, "dha"}, {0x0A71, 0x0A28, "na"}, {0x0A71, 0x0A2A, "pa"},
    {0x0A71, 0x0A2B, "pha"}, {0x0A71, 0x0A2C, "ba"}, {0x0A71, 0x0A2D, "bha"}, {0x0A71, 0x0A2E, "ma"},
    {0x0A71, 0x0A2F, "ya"}, {0x0A71, 0x0A30, "ra"}, {0x0A71, 0x0A32, "la"}, {0x0A71, 0x0A33, "la"},
    {0x0A71, 0x0A35, "va"}, {0x0A71, 0x0A36, "sa"}, {0x0A71, 0x0A38, "sa"}, {0x0A71, 0x0A39, "ha"},
    {0x0A71, 0x0A59, "kha"}, {0x0A71, 0x0A5A, "ga"}, {0x0A71, 0x0A5B, "za"}, {0x0A71, 0x0A5C, "ra"},
    {0x0A71, 0x0A5E, "fa"}, {0x0A71, 0x0A66, "0"}, {0x0A71, 0x0A67, "1"}, {0x0A71, 0x0A68, "2"},
    {0x0A71, 0x0A69, "3"}, {0x0A71, 0x0A6A, "4"}, {0x0A71, 0x0A6B, "5"}, {0x0A71, 0x0A6C, "6"},
    {0x0A71, 0x0A6D, "7"}, {0x0A71, 0x0A6E, "8"}, {0x0A71, 0x0A6F, "9"}, {0x0A71, 0x0A72, ""},
    {0x0A71, 0x0A73, ""}, {0x0A71, 0x0A74, ""}, {0x0A72, 0x0A01, "m"}, {0x0A72, 0x0A02, "m"},
    {0x0A72, 0x0A70, ""}, {0x0A72, 0x0A71, ""}, {0x0A73, 0x0A01, "m"}, {0x0A73, 0x0A02, "m"},
    {0x0A73, 0x0A70, ""}, {0x0A73, 0x0A71, ""}, {0x0A74, 0x0A01, "m"}, {0x0A74, 0x0A02, "m"},
    {0x0A74, 0x0A70, ""}, {0x0A74, 0x0A71, ""}, {0x0A81, 0x0A85, "ma"}, {0x0A81, 0x0A86, "ma"},
    {0x0A81, 0x0A87, "mi"}, {0x0A81, 0x0A88, "mi"}, {0x0A81, 0x0A89, "mu"}, {0x0A81, 0x0A8A, "mu"},
    {0x0A81, 0x0A8B, "mr"}, {0x0A81, 0x0A8C, "ml"}, {0x0A81, 0x0A8D, "me"}, {0x0A81, 0x0A8F, "me"},
    {0x0A81, 0x0A90, "mai"}, {0x0A81, 0x0A91, "mo"}, {0x0A81, 0x0A93, "mo"}, {0x0A81, 0x0A94, "mau"},
    {0x0A81, 0x0A95, "mka"}, {0x0A81, 0x0A96, "mkha"}, {0x0A81, 0x0A97, "mga"}, {0x0A81, 0x0A98, "mgha"},
    {0x0A81, 0x0A99, "mna"}, {0x0A81, 0x0A9A, "mca"}, {0x0A81, 0x0A9B, "mcha"}, {0x0A81, 0x0A9C, "mja"},
    {0x0A81, 0x0A9D, "mjha"}, {0x0A81, 0x0A9E, "mna"}, {0x0A81, 0x0A9F, "mta"}, {0x0A81, 0x0AA0, "mtha"},
    {0x0A81, 0x0AA1, "mda"}, {0x0A81, 0x0AA2, "mdha"}, {0x0A81, 0x0AA3, "mna"}, {0x0A81, 0x0AA4, "mta"},
    {0x0A81, 0x0AA5, "mtha"}, {0x0A81, 0x0AA6, "mda"}, {0x0A81, 0x0AA7, "mdha"}, {0x0A81, 0x0AA8, "mna"},
    {0x0A81, 0x0AAA, "mpa"}, {0x0A81, 0x0AAB, "mpha"}, {0x0A81, 0x0AAC, "mba"}, {0x0A81, 0x0AAD, "mbha"},
    {0x0A81, 0x0AAE, "mma"}, {0x0A81, 0x0AAF, "mya"}, {0x0A81, 0x0AB0, "mra"}, {0x0A81, 0x0AB2, "mla"},
    {0x0A81, 0x0AB3, "mla"}, {0x0A81, 0x0AB5, "mva"}, {0x0A81, 0x0AB6, "msa"}, {0x0A81, 0x0AB7, "msa"},
    {0x0A81, 0x0AB8, "msa"}, {0x0A81, 0x0AB9, "mha"}, {0x0A81, 0x0ABD, "m"}, {0x0A81, 0x0AD0, "m'om"},
    {0x0A81, 0x0AE0, "mr"}, {0x0A81, 0x0AE1, "ml"}, {0x0A81, 0x0AE6, "m0"}, {0x0A81, 0x0AE7, "m1"},
    {0x0A81, 0x0AE8, "m2"}, {0x0A81, 0x0AE9, "m3"}, {0x0A81, 0x0AEA, "m4"}, {0x0A81, 0x0AEB, "m5"},
    {0x0A81, 0x0AEC, "m6"}, {0x0A81, 0x0AED, "m7"}, {0x0A81, 0x0AEE, "m8"}, {0x0A81, 0x0AEF, "m9"},
    {0x0A82, 0x0A85, "ma"}, {0x0A82, 0x0A86, "ma"}, {0x0A82, 0x0A87, "mi"}, {0x0A82, 0x0A88, "mi"},
    {0x0A82, 0x0A89, "mu"}, {0x0A82, 0x0A8A, "mu"}, {0x0A82, 0x0A8B, "mr"}, {0x0A82, 0x0A8C, "ml"},
    {0x0A82, 0x0A8D, "me"}, {0x0A82, 0x0A8F, "me"}, {0x0A82, 0x0A90, "mai"}, {0x0A82, 0x0A91, "mo"},
    {0x0A82, 0x0A93, "mo"}, {0x0A82, 0x0A94, "mau"}, {0x0A82, 0x0A95, "nka"}, {0x0A82, 0x0A96, "nkha"},
    {0x0A82, 0x0A97, "nga"}, {0x0A82, 0x0A98, "ngha"}, {0x0A82, 0x0A99, "nna"}, {0x0A82, 0x0A9A, "nca"},
    {0x0A82, 0x0A9B, "ncha"}, {0x0A82, 0x0A9C, "nja"}, {0x0A82, 0x0A9D, "njha"}, {0x0A82, 0x0A9E, "nna"},
    {0x0A82, 0x0A9F, "nta"}, {0x0A82, 0x0AA0, "ntha"}, {0x0A82, 0x0AA1, "nda"}, {0x0A82, 0x0AA2, "ndha"},
    {0x0A82, 0x0AA3, "nna"}, {0x0A82, 0x0AA4, "nta"}, {0x0A82, 0x0AA5, "ntha"}, {0x0A82, 0x0AA6, "nda"},
    {0x0A82, 0x0AA7, "ndha"}, {0x0A82, 0x0AA8, "nna"}, {0x0A82, 0x0AAA, "mpa"}, {0x0A82, 0x0AAB, "mpha"},
    {0x0A82, 0x0AAC, "mba"}, {0x0A82, 0x0AAD, "mbha"}, {0x0A82, 0x0AAE, "mma"}, {0x0A82, 0x0AAF, "nya"},
    {0x0A82, 0x0AB0, "nra"}, {0x0A82, 0x0AB2, "nla"}, {0x0A82, 0x0AB3, "nla"}, {0x0A82, 0x0AB5, "nva"},
    {0x0A82, 0x0AB6, "nsa"}, {0x0A82, 0x0AB7, "nsa"}, {0x0A82, 0x0AB8, "nsa"}, {0x0A82, 0x0AB9, "nha"},
    {0x0A82, 0x0ABD, "m"}, {0x0A82, 0x0AD0, "m'om"}, {0x0A82, 0x0AE0, "mr"}, {0x0A82, 0x0AE1, "ml"},
    {0x0A82, 0x0AE6, "m0"}, {0x0A82, 0x0AE7, "m1"}, {0x0A82, 0x0AE8, "m2"}, {0x0A82, 0x0AE9, "m3"},
    {0x0A82, 0x0AEA, "m4"}, {0x0A82, 0x0AEB, "m5"}, {0x0A82, 0x0AEC, "m6"}, {0x0A82, 0x0AED, "m7"},
    {0x0A82, 0x0AEE, "m8"}, {0x0A82, 0x0AEF, "m9"}, {0x0A83, 0x0A85, "ha"}, {0x0A83, 0x0A86, "ha"},
    {0x0A83, 0x0A87, "hi"}, {0x0A83, 0x0A88, "hi"}, {0x0A83, 0x0A89, "hu"}, {0x0A83, 0x0A8A, "hu"},
    {0x0A83, 0x0A8B, "hr"}, {0x0A83, 0x0A8C, "hl"}, {0x0A83, 0x0A8D, "he"}, {0x0A83, 0x0A8F, "he"},
    {0x0A83, 0x0A90, "hai"}, {0x0A83, 0x0A91, "ho"}, {0x0A83, 0x0A93, "ho"}, {0x0A83, 0x0A94, "hau"},
    {0x0A83, 0x0A95, "hka"}, {0x0A83, 0x0A96, "hkha"}, {0x0A83, 0x0A97, "hga"}, {0x0A83, 0x0A98, "hgha"},
    {0x0A83, 0x0A99, "hna"}, {0x0A83, 0x0A9A, "hca"}, {0x0A83, 0x0A9B, "hcha"}, {0x0A83, 0x0A9C, "hja"},
    {0x0A83, 0x0A9D, "hjha"}, {0x0A83, 0x0A9E, "hna"}, {0x0A83, 0x0A9F, "hta"}, {0x0A83, 0x0AA0, "htha"},
    {0x0A83, 0x0AA1, "hda"}, {0x0A83, 0x0AA2, "hdha"}, {0x0A83, 0x0AA3, "hna"}, {0x0A83, 0x0AA4, "hta"},
    {0x0A83, 0x0AA5, "htha"}, {0x0A83, 0x0AA6, "hda"}, {0x0A83, 0x0AA7, "hdha"}, {0x0A83, 0x0AA8, "hna"},
    {0x0A83, 0x0AAA, "hpa"}, {0x0A83, 0x0AAB, "hpha"}, {0x0A83, 0x0AAC, "hba"}, {0x0A83, 0x0AAD, "hbha"},
    {0x0A83, 0x0AAE, "hma"}, {0x0A83, 0x0AAF, "hya"}, {0x0A83, 0x0AB0, "hra"}, {0x0A83, 0x0AB2, "hla"},
    {0x0A83, 0x0AB3, "hla"}, {0x0A83, 0x0AB5, "hva"}, {0x0A83, 0x0AB6, "hsa"}, {0x0A83, 0x0AB7, "hsa"},
    {0x0A83, 0x0AB8, "hsa"}, {0x0A83, 0x0AB9, "hha"}, {0x0A83, 0x0ABD, "h"}, {0x0A83, 0x0AD0, "h'om"},
    {0x0A83, 0x0AE0, "hr"}, {0x0A83, 0x0AE1, "hl"}, {0x0A83, 0x0AE6, "h0"}, {0x0A83, 0x0AE7, "h1"},
    {0x0A83, 0x0AE8, "h2"}, {0x0A83, 0x0AE9, "h3"}, {0x0A83, 0x0AEA, "h4"}, {0x0A83, 0x0AEB, "h5"},
    {0x0A83, 0x0AEC, "h6"}, {0x0A83, 0x0AED, "h7"}, {0x0A83, 0x0AEE, "h8"}, {0x0A83, 0x0AEF, "h9"},
    {0x0A85, 0x0A81, "am"}, {0x0A85, 0x0A82, "am"}, {0x0A85, 0x0A83, "ah"}, {0x0A85, 0x0AD0, "a'om"},
    {0x0A86, 0x0A81, "am"}, {0x0A86, 0x0A82, "am"}, {0x0A86, 0x0A83, "ah"}, {0x0A86, 0x0AD0, "a'om"},
    {0x0A87, 0x0A81, "im"}, {0x0A87, 0x0A82, "im"}, {0x0A87, 0x0A83, "ih"}, {0x0A87, 0x0AD0, "i'om"},
    {0x0A88, 0x0A81, "im"}, {0x0A88, 0x0A82, "im"}, {0x0A88, 0x0A83, "ih"}, {0x0A88, 0x0AD0, "i'om"},
    {0x0A89, 0x0A81, "um"}, {0x0A89, 0x0A82, "um"}, {0x0A89, 0x0A83, "uh"}, {0x0A89, 0x0AD0, "u'om"},
    {0x0A8A, 0x0A81, "um"}, {0x0A8A, 0x0A82, "um"}, {0x0A8A, 0x0A83, "uh"}, {0x0A8A, 0x0AD0, "u'om"},
    {0x0A8B, 0x0A81, "rm"}, {0x0A8B, 0x0A82, "rm"}, {0x0A8B, 0x0A83, "rh"}, {0x0A8B, 0x0AD0, "r'om"},
    {0x0A8C, 0x0A81, "lm"}, {0x0A8C, 0x0A82, "lm"}, {0x0A8C, 0x0A83, "lh"}, {0x0A8C, 0x0AD0, "l'om"},
    {0x0A8D, 0x0A81, "em"}, {0x0A8D, 0x0A82, "em"}, {0x0A8D, 0x0A83, "eh"}, {0x0A8D, 0x0AD0, "e'om"},
    {0x0A8F, 0x0A81, "em"}, {0x0A8F, 0x0A82, "em"}, {0x0A8F, 0x0A83, "eh"}, {0x0A8F, 0x0AD0, "e'om"},
    {0x0A90, 0x0A81, "aim"}, {0x0A90, 0x0A82, "aim"}, {0x0A90, 0x0A83, "aih"}, {0x0A90, 0x0AD0, "ai'om"},
    {0x0A91, 0x0A81, "om"}, {0x0A91, 0x0A82, "om"}, {0x0A91, 0x0A83, "oh"}, {0x0A91, 0x0AD0, "o'om"},
    {0x0A93, 0x0A81, "om"}, {0x0A93, 0x0A82, "om"}, {0x0A93, 0x0A83, "oh"}, {0x0A93, 0x0AD0, "o'om"},
    {0x0A94, 0x0A81, "aum"}, {0x0A94, 0x0A82, "aum"}, {0x0A94, 0x0A83, "auh"}, {0x0A94, 0x0AD0, "au'om"},
    {0x0A95, 0x0ABC, "qa"}, {0x0A95, 0x0AD0, "ka'om"}, {0x0A96, 0x0AD0, "kha'om"}, {0x0A97, 0x0AD0, "ga'om"},
    {0x0A98, 0x0AD0, "gha'om"}, {0x0A99, 0x0AD0, "na'om"}, {0x0A9A, 0x0AD0, "ca'om"},
    {0x0A9B, 0x0AD0, "cha'om"}, {0x0A9C, 0x0ABC, "za"}, {0x0A9C, 0x0AD0, "ja'om"}, {0x0A9D, 0x0AD0, "jha'om"},
    {0x0A9E, 0x0AD0, "na'om"}, {0x0A9F, 0x0AD0, "ta'om"}, {0x0AA0, 0x0AD0, "tha'om"}, {0x0AA1, 0x0ABC, "ra"},
    {0x0AA1, 0x0AD0, "da'om"}, {0x0AA2, 0x0ABC, "rha"}, {0x0AA2, 0x0AD0, "dha'om"}, {0x0AA3, 0x0AD0, "na'om"},
    {0x0AA4, 0x0AD0, "ta'om"}, {0x0AA5, 0x0AD0, "tha'om"}, {0x0AA6, 0x0AD0, "da'om"},
    {0x0AA7, 0x0AD0, "dha'om"}, {0x0AA8, 0x0AD0, "na'om"}, {0x0AAA, 0x0AD0, "pa'om"}, {0x0AAB, 0x0ABC, "fa"},
    {0x0AAB, 0x0AD0, "pha'om"}, {0x0AAC, 0x0AD0, "ba'om"}, {0x0AAD, 0x0AD0, "bha'om"},
    {0x0AAE, 0x0AD0, "ma'om"}, {0x0AAF, 0x0AD0, "ya'om"}, {0x0AB0, 0x0AD0, "ra'om"}, {0x0AB2, 0x0AD0, "la'om"},
    {0x0AB3, 0x0AD0, "la'om"}, {0x0AB5, 0x0AD0, "va'om"}, {0x0AB6, 0x0AD0, "sa'om"}, {0x0AB7, 0x0AD0, "sa'om"},
    {0x0AB8, 0x0AD0, "sa'om"}, {0x0AB9, 0x0AD0, "ha'om"}, {0x0ABC, 0x0AD0, "'om"}, {0x0ACD, 0x0AD0, "'om"},
    {0x0AD0, 0x0A81, "'omm"}, {0x0AD0, 0x0A82, "'omm"}, {0x0AD0, 0x0A83, "'omh"}, {0x0AD0, 0x0A85, "'oma"},
    {0x0AD0, 0x0A86, "'oma"}, {0x0AD0, 0x0A87, "'omi"}, {0x0AD0, 0x0A88, "'omi"}, {0x0AD0, 0x0A89, "'omu"},
    {0x0AD0, 0x0A8A, "'omu"}, {0x0AD0, 0x0A8B, "'omr"}, {0x0AD0, 0x0A8C, "'oml"}, {0x0AD0, 0x0A8D, "'ome"},
    {0x0AD0, 0x0A8F, "'ome"}, {0x0AD0, 0x0A90, "'omai"}, {0x0AD0, 0x0A91, "'omo"}, {0x0AD0, 0x0A93, "'omo"},
    {0x0AD0, 0x0A94, "'omau"}, {0x0AD0, 0x0A95, "'omka"}, {0x0AD0, 0x0A96, "'omkha"}, {0x0AD0, 0x0A97, "'omga"},
    {0x0AD0, 0x0A98, "'omgha"}, {0x0AD0, 0x0A99, "'omna"}, {0x0AD0, 0x0A9A, "'omca"},
    {0x0AD0, 0x0A9B, "'omcha"}, {0x0AD0, 0x0A9C, "'omja"}, {0x0AD0, 0x0A9D, "'omjha"},
    {0x0AD0, 0x0A9E, "'omna"}, {0x0AD0, 0x0A9F, "'omta"}, {0x0AD0, 0x0AA0, "'omtha"}, {0x0AD0, 0x0AA1, "'omda"},
    {0x0AD0, 0x0AA2, "'omdha"}, {0x0AD0, 0x0AA3, "'omna"}, {0x0AD0, 0x0AA4, "'omta"},
    {0x0AD0, 0x0AA5, "'omtha"}, {0x0AD0, 0x0AA6, "'omda"}, {0x0AD0, 0x0AA7, "'omdha"},
    {0x0AD0, 0x0AA8, "'omna"}, {0x0AD0, 0x0AAA, "'ompa"}, {0x0AD0, 0x0AAB, "'ompha"}, {0x0AD0, 0x0AAC, "'omba"},
    {0x0AD0, 0x0AAD, "'ombha"}, {0x0AD0, 0x0AAE, "'omma"}, {0x0AD0, 0x0AAF, "'omya"}, {0x0AD0, 0x0AB0, "'omra"},
    {0x0AD0, 0x0AB2, "'omla"}, {0x0AD0, 0x0AB3, "'omla"}, {0x0AD0, 0x0AB5, "'omva"}, {0x0AD0, 0x0AB6, "'omsa"},
    {0x0AD0, 0x0AB7, "'omsa"}, {0x0AD0, 0x0AB8, "'omsa"}, {0x0AD0, 0x0AB9, "'omha"}, {0x0AD0, 0x0ABD, "'om"},
    {0x0AD0, 0x0ABE, "'oma"}, {0x0AD0, 0x0ABF, "'omi"}, {0x0AD0, 0x0AC0, "'omi"}, {0x0AD0, 0x0AC1, "'omu"},
    {0x0AD0, 0x0AC2, "'omu"}, {0x0AD0, 0x0AC3, "'omr"}, {0x0AD0, 0x0AC4, "'omr"}, {0x0AD0, 0x0AC5, "'ome"},
    {0x0AD0, 0x0AC7, "'ome"}, {0x0AD0, 0x0AC8, "'omai"}, {0x0AD0, 0x0AC9, "'omo"}, {0x0AD0, 0x0ACB, "'omo"},
    {0x0AD0, 0x0ACC, "'omau"}, {0x0AD0, 0x0AD0, "'om'om"}, {0x0AD0, 0x0AE0, "'omr"}, {0x0AD0, 0x0AE1, "'oml"},
    {0x0AD0, 0x0AE6, "'om0"}, {0x0AD0, 0x0AE7, "'om1"}, {0x0AD0, 0x0AE8, "'om2"}, {0x0AD0, 0x0AE9, "'om3"},
    {0x0AD0, 0x0AEA, "'om4"}, {0x0AD0, 0x0AEB, "'om5"}, {0x0AD0, 0x0AEC, "'om6"}, {0x0AD0, 0x0AED, "'om7"},
    {0x0AD0, 0x0AEE, "'om8"}, {0x0AD0, 0x0AEF, "'om9"}, {0x0AE0, 0x0A81, "rm"}, {0x0AE0, 0x0A82, "rm"},
    {0x0AE0, 0x0A83, "rh"}, {0x0AE0, 0x0AD0, "r'om"}, {0x0AE1, 0x0A81, "lm"}, {0x0AE1, 0x0A82, "lm"},
    {0x0AE1, 0x0A83, "lh"}, {0x0AE1, 0x0AD0, "l'om"}, {0x0AE6, 0x0AD0, "0'om"}, {0x0AE7, 0x0AD0, "1'om"},
    {0x0AE8, 0x0AD0, "2'om"}, {0x0AE9, 0x0AD0, "3'om"}, {0x0AEA, 0x0AD0, "4'om"}, {0x0AEB, 0x0AD0, "5'om"},
    {0x0AEC, 0x0AD0, "6'om"}, {0x0AED, 0x0AD0, "7'om"}, {0x0AEE, 0x0AD0, "8'om"}, {0x0AEF, 0x0AD0, "9'om"},
    {0x0B01, 0x0B05, "ma"}, {0x0B01, 0x0B06, "ma"}, {0x0B01, 0x0B07, "mi"}, {0x0B01, 0x0B08, "mi"},
    {0x0B01, 0x0B09, "mu"}, {0x0B01, 0x0B0A, "mu"}, {0x0B01, 0x0B0B, "mr"}, {0x0B01, 0x0B0C, "ml"},
    {0x0B01, 0x0B0F, "me"}, {0x0B01, 0x0B10, "mai"}, {0x0B01, 0x0B13, "mo"}, {0x0B01, 0x0B14, "mau"},
    {0x0B01, 0x0B15, "mka"}, {0x0B01, 0x0B16, "mkha"}, {0x0B01, 0x0B17, "mga"}, {0x0B01, 0x0B18, "mgha"},
    {0x0B01, 0x0B19, "mna"}, {0x0B01, 0x0B1A, "mca"}, {0x0B01, 0x0B1B, "mcha"}, {0x0B01, 0x0B1C, "mja"},
    {0x0B01, 0x0B1D, "mjha"}, {0x0B01, 0x0B1E, "mna"}, {0x0B01, 0x0B1F, "mta"}, {0x0B01, 0x0B20, "mtha"},
    {0x0B01, 0x0B21, "mda"}, {0x0B01, 0x0B22, "mdha"}, {0x0B01, 0x0B23, "mna"}, {0x0B01, 0x0B24, "mta"},
    {0x0B01, 0x0B25, "mtha"}, {0x0B01, 0x0B26, "mda"}, {0x0B01, 0x0B27, "mdha"}, {0x0B01, 0x0B28, "mna"},
    {0x0B01, 0x0B2A, "mpa"}, {0x0B01, 0x0B2B, "mpha"}, {0x0B01, 0x0B2C, "mba"}, {0x0B01, 0x0B2D, "mbha"},
    {0x0B01, 0x0B2E, "mma"}, {0x0B01, 0x0B2F, "mya"}, {0x0B01, 0x0B30, "mra"}, {0x0B01, 0x0B32, "mla"},
    {0x0B01, 0x0B33, "mla"}, {0x0B01, 0x0B35, "mva"}, {0x0B01, 0x0B36, "msa"}, {0x0B01, 0x0B37, "msa"},
    {0x0B01, 0x0B38, "msa"}, {0x0B01, 0x0B39, "mha"}, {0x0B01, 0x0B3D, "m"}, {0x0B01, 0x0B5C, "mra"},
    {0x0B01, 0x0B5D, "mrha"}, {0x0B01, 0x0B5F, "mya"}, {0x0B01, 0x0B60, "mr"}, {0x0B01, 0x0B61, "ml"},
    {0x0B01, 0x0B66, "m0"}, {0x0B01, 0x0B67, "m1"}, {0x0B01, 0x0B68, "m2"}, {0x0B01, 0x0B69, "m3"},
    {0x0B01, 0x0B6A, "m4"}, {0x0B01, 0x0B6B, "m5"}, {0x0B01, 0x0B6C, "m6"}, {0x0B01, 0x0B6D, "m7"},
    {0x0B01, 0x0B6E, "m8"}, {0x0B01, 0x0B6F, "m9"}, {0x0B01, 0x0B70, "m"}, {0x0B01, 0x0B71, "mwa"},
    {0x0B02, 0x0B05, "ma"}, {0x0B02, 0x0B06, "ma"}, {0x0B02, 0x0B07, "mi"}, {0x0B02, 0x0B08, "mi"},
    {0x0B02, 0x0B09, "mu"}, {0x0B02, 0x0B0A, "mu"}, {0x0B02, 0x0B0B, "mr"}, {0x0B02, 0x0B0C, "ml"},
    {0x0B02, 0x0B0F, "me"}, {0x0B02, 0x0B10, "mai"}, {0x0B02, 0x0B13, "mo"}, {0x0B02, 0x0B14, "mau"},
    {0x0B02, 0x0B15, "nka"}, {0x0B02, 0x0B16, "nkha"}, {0x0B02, 0x0B17, "nga"}, {0x0B02, 0x0B18, "ngha"},
    {0x0B02, 0x0B19, "nna"}, {0x0B02, 0x0B1A, "nca"}, {0x0B02, 0x0B1B, "ncha"}, {0x0B02, 0x0B1C, "nja"},
    {0x0B02, 0x0B1D, "njha"}, {0x0B02, 0x0B1E, "nna"}, {0x0B02, 0x0B1F, "nta"}, {0x0B02, 0x0B20, "ntha"},
    {0x0B02, 0x0B21, "nda"}, {0x0B02, 0x0B22, "ndha"}, {0x0B02, 0x0B23, "nna"}, {0x0B02, 0x0B24, "nta"},
    {0x0B02, 0x0B25, "ntha"}, {0x0B02, 0x0B26, "nda"}, {0x0B02, 0x0B27, "ndha"}, {0x0B02, 0x0B28, "nna"},
    {0x0B02, 0x0B2A, "mpa"}, {0x0B02, 0x0B2B, "mpha"}, {0x0B02, 0x0B2C, "mba"}, {0x0B02, 0x0B2D, "mbha"},
    {0x0B02, 0x0B2E, "mma"}, {0x0B02, 0x0B2F, "nya"}, {0x0B02, 0x0B30, "nra"}, {0x0B02, 0x0B32, "nla"},
    {0x0B02, 0x0B33, "nla"}, {0x0B02, 0x0B35, "nva"}, {0x0B02, 0x0B36, "nsa"}, {0x0B02, 0x0B37, "nsa"},
    {0x0B02, 0x0B38, "nsa"}, {0x0B02, 0x0B39, "nha"}, {0x0B02, 0x0B3D, "m"}, {0x0B02, 0x0B5C, "nra"},
    {0x0B02, 0x0B5D, "nrha"}, {0x0B02, 0x0B5F, "mya"}, {0x0B02, 0x0B60, "mr"}, {0x0B02, 0x0B61, "ml"},
    {0x0B02, 0x0B66, "m0"}, {0x0B02, 0x0B67, "m1"}, {0x0B02, 0x0B68, "m2"}, {0x0B02, 0x0B69, "m3"},
    {0x0B02, 0x0B6A, "m4"}, {0x0B02, 0x0B6B, "m5"}, {0x0B02, 0x0B6C, "m6"}, {0x0B02, 0x0B6D, "m7"},
    {0x0B02, 0x0B6E, "m8"}, {0x0B02, 0x0B6F, "m9"}, {0x0B02, 0x0B70, "m"}, {0x0B02, 0x0B71, "mwa"},
    {0x0B03, 0x0B05, "ha"}, {0x0B03, 0x0B06, "ha"}, {0x0B03, 0x0B07, "hi"}, {0x0B03, 0x0B08, "hi"},
    {0x0B03, 0x0B09, "hu"}, {0x0B03, 0x0B0A, "hu"}, {0x0B03, 0x0B0B, "hr"}, {0x0B03, 0x0B0C, "hl"},
    {0x0B03, 0x0B0F, "he"}, {0x0B03, 0x0B10, "hai"}, {0x0B03, 0x0B13, "ho"}, {0x0B03, 0x0B14, "hau"},
    {0x0B03, 0x0B15, "hka"}, {0x0B03, 0x0B16, "hkha"}, {0x0B03, 0x0B17, "hga"}, {0x0B03, 0x0B18, "hgha"},
    {0x0B03, 0x0B19, "hna"}, {0x0B03, 0x0B1A, "hca"}, {0x0B03, 0x0B1B, "hcha"}, {0x0B03, 0x0B1C, "hja"},
    {0x0B03, 0x0B1D, "hjha"}, {0x0B03, 0x0B1E, "hna"}, {0x0B03, 0x0B1F, "hta"}, {0x0B03, 0x0B20, "htha"},
    {0x0B03, 0x0B21, "hda"}, {0x0B03, 0x0B22, "hdha"}, {0x0B03, 0x0B23, "hna"}, {0x0B03, 0x0B24, "hta"},
    {0x0B03, 0x0B25, "htha"}, {0x0B03, 0x0B26, "hda"}, {0x0B03, 0x0B27, "hdha"}, {0x0B03, 0x0B28, "hna"},
    {0x0B03, 0x0B2A, "hpa"}, {0x0B03, 0x0B2B, "hpha"}, {0x0B03, 0x0B2C, "hba"}, {0x0B03, 0x0B2D, "hbha"},
    {0x0B03, 0x0B2E, "hma"}, {0x0B03, 0x0B2F, "hya"}, {0x0B03, 0x0B30, "hra"}, {0x0B03, 0x0B32, "hla"},
    {0x0B03, 0x0B33, "hla"}, {0x0B03, 0x0B35, "hva"}, {0x0B03, 0x0B36, "hsa"}, {0x0B03, 0x0B37, "hsa"},
    {0x0B03, 0x0B38, "hsa"}, {0x0B03, 0x0B39, "hha"}, {0x0B03, 0x0B3D, "h"}, {0x0B03, 0x0B5C, "hra"},
    {0x0B03, 0x0B5D, "hrha"}, {0x0B03, 0x0B5F, "hya"}, {0x0B03, 0x0B60, "hr"}, {0x0B03, 0x0B61, "hl"},
    {0x0B03, 0x0B66, "h0"}, {0x0B03, 0x0B67, "h1"}, {0x0B03, 0x0B68, "h2"}, {0x0B03, 0x0B69, "h3"},
    {0x0B03, 0x0B6A, "h4"}, {0x0B03, 0x0B6B, "h5"}, {0x0B03, 0x0B6C, "h6"}, {0x0B03, 0x0B6D, "h7"},
    {0x0B03, 0x0B6E, "h8"}, {0x0B03, 0x0B6F, "h9"}, {0x0B03, 0x0B70, "h"}, {0x0B03, 0x0B71, "hwa"},
    {0x0B05, 0x0B01, "am"}, {0x0B05, 0x0B02, "am"}, {0x0B05, 0x0B03, "ah"}, {0x0B05, 0x0B56, "a"},
    {0x0B05, 0x0B57, "a"}, {0x0B06, 0x0B01, "am"}, {0x0B06, 0x0B02, "am"}, {0x0B06, 0x0B03, "ah"},
    {0x0B06, 0x0B56, "a"}, {0x0B06, 0x0B57, "a"}, {0x0B07, 0x0B01, "im"}, {0x0B07, 0x0B02, "im"},
    {0x0B07, 0x0B03, "ih"}, {0x0B07, 0x0B56, "i"}, {0x0B07, 0x0B57, "i"}, {0x0B08, 0x0B01, "im"},
    {0x0B08, 0x0B02, "im"}, {0x0B08, 0x0B03, "ih"}, {0x0B08, 0x0B56, "i"}, {0x0B08, 0x0B57, "i"},
    {0x0B09, 0x0B01, "um"}, {0x0B09, 0x0B02, "um"}, {0x0B09, 0x0B03, "uh"}, {0x0B09, 0x0B56, "u"},
    {0x0B09, 0x0B57, "u"}, {0x0B0A, 0x0B01, "um"}, {0x0B0A, 0x0B02, "um"}, {0x0B0A, 0x0B03, "uh"},
    {0x0B0A, 0x0B56, "u"}, {0x0B0A, 0x0B57, "u"}, {0x0B0B, 0x0B01, "rm"}, {0x0B0B, 0x0B02, "rm"},
    {0x0B0B, 0x0B03, "rh"}, {0x0B0B, 0x0B56, "r"}, {0x0B0B, 0x0B57, "r"}, {0x0B0C, 0x0B01, "lm"},
    {0x0B0C, 0x0B02, "lm"}, {0x0B0C, 0x0B03, "lh"}, {0x0B0C, 0x0B56, "l"}, {0x0B0C, 0x0B57, "l"},
    {0x0B0F, 0x0B01, "em"}, {0x0B0F, 0x0B02, "em"}, {0x0B0F, 0x0B03, "eh"}, {0x0B0F, 0x0B56, "e"},
    {0x0B0F, 0x0B57, "e"}, {0x0B10, 0x0B01, "aim"}, {0x0B10, 0x0B02, "aim"}, {0x0B10, 0x0B03, "aih"},
    {0x0B10, 0x0B56, "ai"}, {0x0B10, 0x0B57, "ai"}, {0x0B13, 0x0B01, "om"}, {0x0B13, 0x0B02, "om"},
    {0x0B13, 0x0B03, "oh"}, {0x0B13, 0x0B56, "o"}, {0x0B13, 0x0B57, "o"}, {0x0B14, 0x0B01, "aum"},
    {0x0B14, 0x0B02, "aum"}, {0x0B14, 0x0B03, "auh"}, {0x0B14, 0x0B56, "au"}, {0x0B14, 0x0B57, "au"},
    {0x0B15, 0x0B3C, "qa"}, {0x0B1C, 0x0B3C, "za"}, {0x0B21, 0x0B3C, "ra"}, {0x0B22, 0x0B3C, "rha"},
    {0x0B2B, 0x0B3C, "fa"}, {0x0B56, 0x0B05, "a"}, {0x0B56, 0x0B06, "a"}, {0x0B56, 0x0B07, "i"},
    {0x0B56, 0x0B08, "i"}, {0x0B56, 0x0B09, "u"}, {0x0B56, 0x0B0A, "u"}, {0x0B56, 0x0B0B, "r"},
    {0x0B56, 0x0B0C, "l"}, {0x0B56, 0x0B0F, "e"}, {0x0B56, 0x0B10, "ai"}, {0x0B56, 0x0B13, "o"},
    {0x0B56, 0x0B14, "au"}, {0x0B56, 0x0B15, "ka"}, {0x0B56, 0x0B16, "kha"}, {0x0B56, 0x0B17, "ga"},
    {0x0B56, 0x0B18, "gha"}, {0x0B56, 0x0B19, "na"}, {0x0B56, 0x0B1A, "ca"}, {0x0B56, 0x0B1B, "cha"},
    {0x0B56, 0x0B1C, "ja"}, {0x0B56, 0x0B1D, "jha"}, {0x0B56, 0x0B1E, "na"}, {0x0B56, 0x0B1F, "ta"},
    {0x0B56, 0x0B20, "tha"}, {0x0B56, 0x0B21, "da"}, {0x0B56, 0x0B22, "dha"}, {0x0B56, 0x0B23, "na"},
    {0x0B56, 0x0B24, "ta"}, {0x0B56, 0x0B25, "tha"}, {0x0B56, 0x0B26, "da"}, {0x0B56, 0x0B27, "dha"},
    {0x0B56, 0x0B28, "na"}, {0x0B56, 0x0B2A, "pa"}, {0x0B56, 0x0B2B, "pha"}, {0x0B56, 0x0B2C, "ba"},
    {0x0B56, 0x0B2D, "bha"}, {0x0B56, 0x0B2E, "ma"}, {0x0B56, 0x0B2F, "ya"}, {0x0B56, 0x0B30, "ra"},
    {0x0B56, 0x0B32, "la"}, {0x0B56, 0x0B33, "la"}, {0x0B56, 0x0B35, "va"}, {0x0B56, 0x0B36, "sa"},
    {0x0B56, 0x0B37, "sa"}, {0x0B56, 0x0B38, "sa"}, {0x0B56, 0x0B39, "ha"}, {0x0B56, 0x0B5C, "ra"},
    {0x0B56, 0x0B5D, "rha"}, {0x0B56, 0x0B5F, "ya"}, {0x0B56, 0x0B60, "r"}, {0x0B56, 0x0B61, "l"},
    {0x0B56, 0x0B66, "0"}, {0x0B56, 0x0B67, "1"}, {0x0B56, 0x0B68, "2"}, {0x0B56, 0x0B69, "3"},
    {0x0B56, 0x0B6A, "4"}, {0x0B56, 0x0B6B, "5"}, {0x0B56, 0x0B6C, "6"}, {0x0B56, 0x0B6D, "7"},
    {0x0B56, 0x0B6E, "8"}, {0x0B56, 0x0B6F, "9"}, {0x0B56, 0x0B70, ""}, {0x0B56, 0x0B71, "wa"},
    {0x0B57, 0x0B05, "a"}, {0x0B57, 0x0B06, "a"}, {0x0B57, 0x0B07, "i"}, {0x0B57, 0x0B08, "i"},
    {0x0B57, 0x0B09, "u"}, {0x0B57, 0x0B0A, "u"}, {0x0B57, 0x0B0B, "r"}, {0x0B57, 0x0B0C, "l"},
    {0x0B57, 0x0B0F, "e"}, {0x0B57, 0x0B10, "ai"}, {0x0B57, 0x0B13, "o"}, {0x0B57, 0x0B14, "au"},
    {0x0B57, 0x0B15, "ka"}, {0x0B57, 0x0B16, "kha"}, {0x0B57, 0x0B17, "ga"}, {0x0B57, 0x0B18, "gha"},
    {0x0B57, 0x0B19, "na"}, {0x0B57, 0x0B1A, "ca"}, {0x0B57, 0x0B1B, "cha"}, {0x0B57, 0x0B1C, "ja"},
    {0x0B57, 0x0B1D, "jha"}, {0x0B57, 0x0B1E, "na"}, {0x0B57, 0x0B1F, "ta"}, {0x0B57, 0x0B20, "tha"},
    {0x0B57, 0x0B21, "da"}, {0x0B57, 0x0B22, "dha"}, {0x0B57, 0x0B23, "na"}, {0x0B57, 0x0B24, "ta"},
    {0x0B57, 0x0B25, "tha"}, {0x0B57, 0x0B26, "da"}, {0x0B57, 0x0B27, "dha"}, {0x0B57, 0x0B28, "na"},
    {0x0B57, 0x0B2A, "pa"}, {0x0B57, 0x0B2B, "pha"}, {0x0B57, 0x0B2C, "ba"}, {0x0B57, 0x0B2D, "bha"},
    {0x0B57, 0x0B2E, "ma"}, {0x0B57, 0x0B2F, "ya"}, {0x0B57, 0x0B30, "ra"}, {0x0B57, 0x0B32, "la"},
    {0x0B57, 0x0B33, "la"}, {0x0B57, 0x0B35, "va"}, {0x0B57, 0x0B36, "sa"}, {0x0B57, 0x0B37, "sa"},
    {0x0B57, 0x0B38, "sa"}, {0x0B57, 0x0B39, "ha"}, {0x0B57, 0x0B5C, "ra"}, {0x0B57, 0x0B5D, "rha"},
    {0x0B57, 0x0B5F, "ya"}, {0x0B57, 0x0B60, "r"}, {0x0B57, 0x0B61, "l"}, {0x0B57, 0x0B66, "0"},
    {0x0B57, 0x0B67, "1"}, {0x0B57, 0x0B68, "2"}, {0x0B57, 0x0B69, "3"}, {0x0B57, 0x0B6A, "4"},
    {0x0B57, 0x0B6B, "5"}, {0x0B57, 0x0B6C, "6"}, {0x0B57, 0x0B6D, "7"}, {0x0B57, 0x0B6E, "8"},
    {0x0B57, 0x0B6F, "9"}, {0x0B57, 0x0B70, ""}, {0x0B57, 0x0B71, "wa"}, {0x0B60, 0x0B01, "rm"},
    {0x0B60, 0x0B02, "rm"}, {0x0B60, 0x0B03, "rh"}, {0x0B60, 0x0B56, "r"}, {0x0B60, 0x0B57, "r"},
    {0x0B61, 0x0B01, "lm"}, {0x0B61, 0x0B02, "lm"}, {0x0B61, 0x0B03, "lh"}, {0x0B61, 0x0B56, "l"},
    {0x0B61, 0x0B57, "l"}, {0x0B82, 0x0B83, "mh"}, {0x0B82, 0x0B85, "ma"}, {0x0B82, 0x0B86, "ma"},
    {0x0B82, 0x0B87, "mi"}, {0x0B82, 0x0B88, "mi"}, {0x0B82, 0x0B89, "mu"}, {0x0B82, 0x0B8A, "mu"},
    {0x0B82, 0x0B8E, "me"}, {0x0B82, 0x0B8F, "me"}, {0x0B82, 0x0B90, "mai"}, {0x0B82, 0x0B92, "mo"},
    {0x0B82, 0x0B93, "mo"}, {0x0B82, 0x0B94, "mau"}, {0x0B82, 0x0B95, "nka"}, {0x0B82, 0x0B99, "nna"},
    {0x0B82, 0x0B9A, "nca"}, {0x0B82, 0x0B9C, "nja"}, {0x0B82, 0x0B9E, "nna"}, {0x0B82, 0x0B9F, "nta"},
    {0x0B82, 0x0BA3, "nna"}, {0x0B82, 0x0BA4, "nta"}, {0x0B82, 0x0BA8, "nna"}, {0x0B82, 0x0BA9, "mna"},
    {0x0B82, 0x0BAA, "mpa"}, {0x0B82, 0x0BAE, "mma"}, {0x0B82, 0x0BAF, "nya"}, {0x0B82, 0x0BB0, "nra"},
    {0x0B82, 0x0BB1, "mra"}, {0x0B82, 0x0BB2, "nla"}, {0x0B82, 0x0BB3, "nla"}, {0x0B82, 0x0BB4, "mla"},
    {0x0B82, 0x0BB5, "nva"}, {0x0B82, 0x0BB6, "nsa"}, {0x0B82, 0x0BB7, "nsa"}, {0x0B82, 0x0BB8, "nsa"},
    {0x0B82, 0x0BB9, "nha"}, {0x0B82, 0x0BE6, "m0"}, {0x0B82, 0x0BE7, "m1"}, {0x0B82, 0x0BE8, "m2"},
    {0x0B82, 0x0BE9, "m3"}, {0x0B82, 0x0BEA, "m4"}, {0x0B82, 0x0BEB, "m5"}, {0x0B82, 0x0BEC, "m6"},
    {0x0B82, 0x0BED, "m7"}, {0x0B82, 0x0BEE, "m8"}, {0x0B82, 0x0BEF, "m9"}, {0x0B82, 0x0BF0, "m10"},
    {0x0B82, 0x0BF1, "m100"}, {0x0B82, 0x0BF2, "m1000"}, {0x0B83, 0x0B82, "hm"}, {0x0B83, 0x0BD7, "h"},
    {0x0B85, 0x0B82, "am"}, {0x0B85, 0x0BD7, "a"}, {0x0B86, 0x0B82, "am"}, {0x0B86, 0x0BD7, "a"},
    {0x0B87, 0x0B82, "im"}, {0x0B87, 0x0BD7, "i"}, {0x0B88, 0x0B82, "im"}, {0x0B88, 0x0BD7, "i"},
    {0x0B89, 0x0B82, "um"}, {0x0B89, 0x0BD7, "u"}, {0x0B8A, 0x0B82, "um"}, {0x0B8A, 0x0BD7, "u"},
    {0x0B8E, 0x0B82, "em"}, {0x0B8E, 0x0BD7, "e"}, {0x0B8F, 0x0B82, "em"}, {0x0B8F, 0x0BD7, "e"},
    {0x0B90, 0x0B82, "aim"}, {0x0B90, 0x0BD7, "ai"}, {0x0B92, 0x0B82, "om"}, {0x0B92, 0x0BD7, "au"},
    {0x0B93, 0x0B82, "om"}, {0x0B93, 0x0BD7, "o"}, {0x0B94, 0x0B82, "aum"}, {0x0B94, 0x0BD7, "au"},
    {0x0BD7, 0x0B83, "h"}, {0x0BD7, 0x0B85, "a"}, {0x0BD7, 0x0B86, "a"}, {0x0BD7, 0x0B87, "i"},
    {0x0BD7, 0x0B88, "i"}, {0x0BD7, 0x0B89, "u"}, {0x0BD7, 0x0B8A, "u"}, {0x0BD7, 0x0B8E, "e"},
    {0x0BD7, 0x0B8F, "e"}, {0x0BD7, 0x0B90, "ai"}, {0x0BD7, 0x0B92, "o"}, {0x0BD7, 0x0B93, "o"},
    {0x0BD7, 0x0B94, "au"}, {0x0BD7, 0x0B95, "ka"}, {0x0BD7, 0x0B99, "na"}, {0x0BD7, 0x0B9A, "ca"},
    {0x0BD7, 0x0B9C, "ja"}, {0x0BD7, 0x0B9E, "na"}, {0x0BD7, 0x0B9F, "ta"}, {0x0BD7, 0x0BA3, "na"},
    {0x0BD7, 0x0BA4, "ta"}, {0x0BD7, 0x0BA8, "na"}, {0x0BD7, 0x0BA9, "na"}, {0x0BD7, 0x0BAA, "pa"},
    {0x0BD7, 0x0BAE, "ma"}, {0x0BD7, 0x0BAF, "ya"}, {0x0BD7, 0x0BB0, "ra"}, {0x0BD7, 0x0BB1, "ra"},
    {0x0BD7, 0x0BB2, "la"}, {0x0BD7, 0x0BB3, "la"}, {0x0BD7, 0x0BB4, "la"}, {0x0BD7, 0x0BB5, "va"},
    {0x0BD7, 0x0BB6, "sa"}, {0x0BD7, 0x0BB7, "sa"}, {0x0BD7, 0x0BB8, "sa"}, {0x0BD7, 0x0BB9, "ha"},
    {0x0BD7, 0x0BE6, "0"}, {0x0BD7, 0x0BE7, "1"}, {0x0BD7, 0x0BE8, "2"}, {0x0BD7, 0x0BE9, "3"},
    {0x0BD7, 0x0BEA, "4"}, {0x0BD7, 0x0BEB, "5"}, {0x0BD7, 0x0BEC, "6"}, {0x0BD7, 0x0BED, "7"},
    {0x0BD7, 0x0BEE, "8"}, {0x0BD7, 0x0BEF, "9"}, {0x0BD7, 0x0BF0, "10"}, {0x0BD7, 0x0BF1, "100"},
    {0x0BD7, 0x0BF2, "1000"}, {0x0C01, 0x0C05, "ma"}, {0x0C01, 0x0C06, "ma"}, {0x0C01, 0x0C07, "mi"},
    {0x0C01, 0x0C08, "mi"}, {0x0C01, 0x0C09, "mu"}, {0x0C01, 0x0C0A, "mu"}, {0x0C01, 0x0C0B, "mr"},
    {0x0C01, 0x0C0C, "ml"}, {0x0C01, 0x0C0E, "me"}, {0x0C01, 0x0C0F, "me"}, {0x0C01, 0x0C10, "mai"},
    {0x0C01, 0x0C12, "mo"}, {0x0C01, 0x0C13, "mo"}, {0x0C01, 0x0C14, "mau"}, {0x0C01, 0x0C15, "mka"},
    {0x0C01, 0x0C16, "mkha"}, {0x0C01, 0x0C17, "mga"}, {0x0C01, 0x0C18, "mgha"}, {0x0C01, 0x0C19, "mna"},
    {0x0C01, 0x0C1A, "mca"}, {0x0C01, 0x0C1B, "mcha"}, {0x0C01, 0x0C1C, "mja"}, {0x0C01, 0x0C1D, "mjha"},
    {0x0C01, 0x0C1E, "mna"}, {0x0C01, 0x0C1F, "mta"}, {0x0C01, 0x0C20, "mtha"}, {0x0C01, 0x0C21, "mda"},
    {0x0C01, 0x0C22, "mdha"}, {0x0C01, 0x0C23, "mna"}, {0x0C01, 0x0C24, "mta"}, {0x0C01, 0x0C25, "mtha"},
    {0x0C01, 0x0C26, "mda"}, {0x0C01, 0x0C27, "mdha"}, {0x0C01, 0x0C28, "mna"}, {0x0C01, 0x0C2A, "mpa"},
    {0x0C01, 0x0C2B, "mpha"}, {0x0C01, 0x0C2C, "mba"}, {0x0C01, 0x0C2D, "mbha"}, {0x0C01, 0x0C2E, "mma"},
    {0x0C01, 0x0C2F, "mya"}, {0x0C01, 0x0C30, "mra"}, {0x0C01, 0x0C31, "mra"}, {0x0C01, 0x0C32, "mla"},
    {0x0C01, 0x0C33, "mla"}, {0x0C01, 0x0C35, "mva"}, {0x0C01, 0x0C36, "msa"}, {0x0C01, 0x0C37, "msa"},
    {0x0C01, 0x0C38, "msa"}, {0x0C01, 0x0C39, "mha"}, {0x0C01, 0x0C60, "mr"}, {0x0C01, 0x0C61, "ml"},
    {0x0C01, 0x0C66, "m0"}, {0x0C01, 0x0C67, "m1"}, {0x0C01, 0x0C68, "m2"}, {0x0C01, 0x0C69, "m3"},
    {0x0C01, 0x0C6A, "m4"}, {0x0C01, 0x0C6B, "m5"}, {0x0C01, 0x0C6C, "m6"}, {0x0C01, 0x0C6D, "m7"},
    {0x0C01, 0x0C6E, "m8"}, {0x0C01, 0x0C6F, "m9"}, {0x0C02, 0x0C05, "ma"}, {0x0C02, 0x0C06, "ma"},
    {0x0C02, 0x0C07, "mi"}, {0x0C02, 0x0C08, "mi"}, {0x0C02, 0x0C09, "mu"}, {0x0C02, 0x0C0A, "mu"},
    {0x0C02, 0x0C0B, "mr"}, {0x0C02, 0x0C0C, "ml"}, {0x0C02, 0x0C0E, "me"}, {0x0C02, 0x0C0F, "me"},
    {0x0C02, 0x0C10, "mai"}, {0x0C02, 0x0C12, "mo"}, {0x0C02, 0x0C13, "mo"}, {0x0C02, 0x0C14, "mau"},
    {0x0C02, 0x0C15, "nka"}, {0x0C02, 0x0C16, "nkha"}, {0x0C02, 0x0C17, "nga"}, {0x0C02, 0x0C18, "ngha"},
    {0x0C02, 0x0C19, "nna"}, {0x0C02, 0x0C1A, "nca"}, {0x0C02, 0x0C1B, "ncha"}, {0x0C02, 0x0C1C, "nja"},
    {0x0C02, 0x0C1D, "njha"}, {0x0C02, 0x0C1E, "nna"}, {0x0C02, 0x0C1F, "nta"}, {0x0C02, 0x0C20, "ntha"},
    {0x0C02, 0x0C21, "nda"}, {0x0C02, 0x0C22, "ndha"}, {0x0C02, 0x0C23, "nna"}, {0x0C02, 0x0C24, "nta"},
    {0x0C02, 0x0C25, "ntha"}, {0x0C02, 0x0C26, "nda"}, {0x0C02, 0x0C27, "ndha"}, {0x0C02, 0x0C28, "nna"},
    {0x0C02, 0x0C2A, "mpa"}, {0x0C02, 0x0C2B, "mpha"}, {0x0C02, 0x0C2C, "mba"}, {0x0C02, 0x0C2D, "mbha"},
    {0x0C02, 0x0C2E, "mma"}, {0x0C02, 0x0C2F, "nya"}, {0x0C02, 0x0C30, "nra"}, {0x0C02, 0x0C31, "mra"},
    {0x0C02, 0x0C32, "nla"}, {0x0C02, 0x0C33, "nla"}, {0x0C02, 0x0C35, "nva"}, {0x0C02, 0x0C36, "nsa"},
    {0x0C02, 0x0C37, "nsa"}, {0x0C02, 0x0C38, "nsa"}, {0x0C02, 0x0C39, "nha"}, {0x0C02, 0x0C60, "mr"},
    {0x0C02, 0x0C61, "ml"}, {0x0C02, 0x0C66, "m0"}, {0x0C02, 0x0C67, "m1"}, {0x0C02, 0x0C68, "m2"},
    {0x0C02, 0x0C69, "m3"}, {0x0C02, 0x0C6A, "m4"}, {0x0C02, 0x0C6B, "m5"}, {0x0C02, 0x0C6C, "m6"},
    {0x0C02, 0x0C6D, "m7"}, {0x0C02, 0x0C6E, "m8"}, {0x0C02, 0x0C6F, "m9"}, {0x0C03, 0x0C05, "ha"},
    {0x0C03, 0x0C06, "ha"}, {0x0C03, 0x0C07, "hi"}, {0x0C03, 0x0C08, "hi"}, {0x0C03, 0x0C09, "hu"},
    {0x0C03, 0x0C0A, "hu"}, {0x0C03, 0x0C0B, "hr"}, {0x0C03, 0x0C0C, "hl"}, {0x0C03, 0x0C0E, "he"},
    {0x0C03, 0x0C0F, "he"}, {0x0C03, 0x0C10, "hai"}, {0x0C03, 0x0C12, "ho"}, {0x0C03, 0x0C13, "ho"},
    {0x0C03, 0x0C14, "hau"}, {0x0C03, 0x0C15, "hka"}, {0x0C03, 0x0C16, "hkha"}, {0x0C03, 0x0C17, "hga"},
    {0x0C03, 0x0C18, "hgha"}, {0x0C03, 0x0C19, "hna"}, {0x0C03, 0x0C1A, "hca"}, {0x0C03, 0x0C1B, "hcha"},
    {0x0C03, 0x0C1C, "hja"}, {0x0C03, 0x0C1D, "hjha"}, {0x0C03, 0x0C1E, "hna"}, {0x0C03, 0x0C1F, "hta"},
    {0x0C03, 0x0C20, "htha"}, {0x0C03, 0x0C21, "hda"}, {0x0C03, 0x0C22, "hdha"}, {0x0C03, 0x0C23, "hna"},
    {0x0C03, 0x0C24, "hta"}, {0x0C03, 0x0C25, "htha"}, {0x0C03, 0x0C26, "hda"}, {0x0C03, 0x0C27, "hdha"},
    {0x0C03, 0x0C28, "hna"}, {0x0C03, 0x0C2A, "hpa"}, {0x0C03, 0x0C2B, "hpha"}, {0x0C03, 0x0C2C, "hba"},
    {0x0C03, 0x0C2D, "hbha"}, {0x0C03, 0x0C2E, "hma"}, {0x0C03, 0x0C2F, "hya"}, {0x0C03, 0x0C30, "hra"},
    {0x0C03, 0x0C31, "hra"}, {0x0C03, 0x0C32, "hla"}, {0x0C03, 0x0C33, "hla"}, {0x0C03, 0x0C35, "hva"},
    {0x0C03, 0x0C36, "hsa"}, {0x0C03, 0x0C37, "hsa"}, {0x0C03, 0x0C38, "hsa"}, {0x0C03, 0x0C39, "hha"},
    {0x0C03, 0x0C60, "hr"}, {0x0C03, 0x0C61, "hl"}, {0x0C03, 0x0C66, "h0"}, {0x0C03, 0x0C67, "h1"},
    {0x0C03, 0x0C68, "h2"}, {0x0C03, 0x0C69, "h3"}, {0x0C03, 0x0C6A, "h4"}, {0x0C03, 0x0C6B, "h5"},
    {0x0C03, 0x0C6C, "h6"}, {0x0C03, 0x0C6D, "h7"}, {0x0C03, 0x0C6E, "h8"}, {0x0C03, 0x0C6F, "h9"},
    {0x0C05, 0x0C01, "am"}, {0x0C05, 0x0C02, "am"}, {0x0C05, 0x0C03, "ah"}, {0x0C05, 0x0C55, "a"},
    {0x0C05, 0x0C56, "a"}, {0x0C06, 0x0C01, "am"}, {0x0C06, 0x0C02, "am"}, {0x0C06, 0x0C03, "ah"},
    {0x0C06, 0x0C55, "a"}, {0x0C06, 0x0C56, "a"}, {0x0C07, 0x0C01, "im"}, {0x0C07, 0x0C02, "im"},
    {0x0C07, 0x0C03, "ih"}, {0x0C07, 0x0C55, "i"}, {0x0C07, 0x0C56, "i"}, {0x0C08, 0x0C01, "im"},
    {0x0C08, 0x0C02, "im"}, {0x0C08, 0x0C03, "ih"}, {0x0C08, 0x0C55, "i"}, {0x0C08, 0x0C56, "i"},
    {0x0C09, 0x0C01, "um"}, {0x0C09, 0x0C02, "um"}, {0x0C09, 0x0C03, "uh"}, {0x0C09, 0x0C55, "u"},
    {0x0C09, 0x0C56, "u"}, {0x0C0A, 0x0C01, "um"}, {0x0C0A, 0x0C02, "um"}, {0x0C0A, 0x0C03, "uh"},
    {0x0C0A, 0x0C55, "u"}, {0x0C0A, 0x0C56, "u"}, {0x0C0B, 0x0C01, "rm"}, {0x0C0B, 0x0C02, "rm"},
    {0x0C0B, 0x0C03, "rh"}, {0x0C0B, 0x0C55, "r"}, {0x0C0B, 0x0C56, "r"}, {0x0C0C, 0x0C01, "lm"},
    {0x0C0C, 0x0C02, "lm"}, {0x0C0C, 0x0C03, "lh"}, {0x0C0C, 0x0C55, "l"}, {0x0C0C, 0x0C56, "l"},
    {0x0C0E, 0x0C01, "em"}, {0x0C0E, 0x0C02, "em"}, {0x0C0E, 0x0C03, "eh"}, {0x0C0E, 0x0C55, "e"},
    {0x0C0E, 0x0C56, "e"}, {0x0C0F, 0x0C01, "em"}, {0x0C0F, 0x0C02, "em"}, {0x0C0F, 0x0C03, "eh"},
    {0x0C0F, 0x0C55, "e"}, {0x0C0F, 0x0C56, "e"}, {0x0C10, 0x0C01, "aim"}, {0x0C10, 0x0C02, "aim"},
    {0x0C10, 0x0C03, "aih"}, {0x0C10, 0x0C55, "ai"}, {0x0C10, 0x0C56, "ai"}, {0x0C12, 0x0C01, "om"},
    {0x0C12, 0x0C02, "om"}, {0x0C12, 0x0C03, "oh"}, {0x0C12, 0x0C55, "o"}, {0x0C12, 0x0C56, "o"},
    {0x0C13, 0x0C01, "om"}, {0x0C13, 0x0C02, "om"}, {0x0C13, 0x0C03, "oh"}, {0x0C13, 0x0C55, "o"},
    {0x0C13, 0x0C56, "o"}, {0x0C14, 0x0C01, "aum"}, {0x0C14, 0x0C02, "aum"}, {0x0C14, 0x0C03, "auh"},
    {0x0C14, 0x0C55, "au"}, {0x0C14, 0x0C56, "au"}, {0x0C55, 0x0C05, "a"}, {0x0C55, 0x0C06, "a"},
    {0x0C55, 0x0C07, "i"}, {0x0C55, 0x0C08, "i"}, {0x0C55, 0x0C09, "u"}, {0x0C55, 0x0C0A, "u"},
    {0x0C55, 0x0C0B, "r"}, {0x0C55, 0x0C0C, "l"}, {0x0C55, 0x0C0E, "e"}, {0x0C55, 0x0C0F, "e"},
    {0x0C55, 0x0C10, "ai"}, {0x0C55, 0x0C12, "o"}, {0x0C55, 0x0C13, "o"}, {0x0C55, 0x0C14, "au"},
    {0x0C55, 0x0C15, "ka"}, {0x0C55, 0x0C16, "kha"}, {0x0C55, 0x0C17, "ga"}, {0x0C55, 0x0C18, "gha"},
    {0x0C55, 0x0C19, "na"}, {0x0C55, 0x0C1A, "ca"}, {0x0C55, 0x0C1B, "cha"}, {0x0C55, 0x0C1C, "ja"},
    {0x0C55, 0x0C1D, "jha"}, {0x0C55, 0x0C1E, "na"}, {0x0C55, 0x0C1F, "ta"}, {0x0C55, 0x0C20, "tha"},
    {0x0C55, 0x0C21, "da"}, {0x0C55, 0x0C22, "dha"}, {0x0C55, 0x0C23, "na"}, {0x0C55, 0x0C24, "ta"},
    {0x0C55, 0x0C25, "tha"}, {0x0C55, 0x0C26, "da"}, {0x0C55, 0x0C27, "dha"}, {0x0C55, 0x0C28, "na"},
    {0x0C55, 0x0C2A, "pa"}, {0x0C55, 0x0C2B, "pha"}, {0x0C55, 0x0C2C, "ba"}, {0x0C55, 0x0C2D, "bha"},
    {0x0C55, 0x0C2E, "ma"}, {0x0C55, 0x0C2F, "ya"}, {0x0C55, 0x0C30, "ra"}, {0x0C55, 0x0C31, "ra"},
    {0x0C55, 0x0C32, "la"}, {0x0C55, 0x0C33, "la"}, {0x0C55, 0x0C35, "va"}, {0x0C55, 0x0C36, "sa"},
    {0x0C55, 0x0C37, "sa"}, {0x0C55, 0x0C38, "sa"}, {0x0C55, 0x0C39, "ha"}, {0x0C55, 0x0C60, "r"},
    {0x0C55, 0x0C61, "l"}, {0x0C55, 0x0C66, "0"}, {0x0C55, 0x0C67, "1"}, {0x0C55, 0x0C68, "2"},
    {0x0C55, 0x0C69, "3"}, {0x0C55, 0x0C6A, "4"}, {0x0C55, 0x0C6B, "5"}, {0x0C55, 0x0C6C, "6"},
    {0x0C55, 0x0C6D, "7"}, {0x0C55, 0x0C6E, "8"}, {0x0C55, 0x0C6F, "9"}, {0x0C56, 0x0C05, "a"},
    {0x0C56, 0x0C06, "a"}, {0x0C56, 0x0C07, "i"}, {0x0C56, 0x0C08, "i"}, {0x0C56, 0x0C09, "u"},
    {0x0C56, 0x0C0A, "u"}, {0x0C56, 0x0C0B, "r"}, {0x0C56, 0x0C0C, "l"}, {0x0C56, 0x0C0E, "e"},
    {0x0C56, 0x0C0F, "e"}, {0x0C56, 0x0C10, "ai"}, {0x0C56, 0x0C12, "o"}, {0x0C56, 0x0C13, "o"},
    {0x0C56, 0x0C14, "au"}, {0x0C56, 0x0C15, "ka"}, {0x0C56, 0x0C16, "kha"}, {0x0C56, 0x0C17, "ga"},
    {0x0C56, 0x0C18, "gha"}, {0x0C56, 0x0C19, "na"}, {0x0C56, 0x0C1A, "ca"}, {0x0C56, 0x0C1B, "cha"},
    {0x0C56, 0x0C1C, "ja"}, {0x0C56, 0x0C1D, "jha"}, {0x0C56, 0x0C1E, "na"}, {0x0C56, 0x0C1F, "ta"},
    {0x0C56, 0x0C20, "tha"}, {0x0C56, 0x0C21, "da"}, {0x0C56, 0x0C22, "dha"}, {0x0C56, 0x0C23, "na"},
    {0x0C56, 0x0C24, "ta"}, {0x0C56, 0x0C25, "tha"}, {0x0C56, 0x0C26, "da"}, {0x0C56, 0x0C27, "dha"},
    {0x0C56, 0x0C28, "na"}, {0x0C56, 0x0C2A, "pa"}, {0x0C56, 0x0C2B, "pha"}, {0x0C56, 0x0C2C, "ba"},
    {0x0C56, 0x0C2D, "bha"}, {0x0C56, 0x0C2E, "ma"}, {0x0C56, 0x0C2F, "ya"}, {0x0C56, 0x0C30, "ra"},
    {0x0C56, 0x0C31, "ra"}, {0x0C56, 0x0C32, "la"}, {0x0C56, 0x0C33, "la"}, {0x0C56, 0x0C35, "va"},
    {0x0C56, 0x0C36, "sa"}, {0x0C56, 0x0C37, "sa"}, {0x0C56, 0x0C38, "sa"}, {0x0C56, 0x0C39, "ha"},
    {0x0C56, 0x0C60, "r"}, {0x0C56, 0x0C61, "l"}, {0x0C56, 0x0C66, "0"}, {0x0C56, 0x0C67, "1"},
    {0x0C56, 0x0C68, "2"}, {0x0C56, 0x0C69, "3"}, {0x0C56, 0x0C6A, "4"}, {0x0C56, 0x0C6B, "5"},
    {0x0C56, 0x0C6C, "6"}, {0x0C56, 0x0C6D, "7"}, {0x0C56, 0x0C6E, "8"}, {0x0C56, 0x0C6F, "9"},
    {0x0C60, 0x0C01, "rm"}, {0x0C60, 0x0C02, "rm"}, {0x0C60, 0x0C03, "rh"}, {0x0C60, 0x0C55, "r"},
    {0x0C60, 0x0C56, "r"}, {0x0C61, 0x0C01, "lm"}, {0x0C61, 0x0C02, "lm"}, {0x0C61, 0x0C03, "lh"},
    {0x0C61, 0x0C55, "l"}, {0x0C61, 0x0C56, "l"}, {0x0C82, 0x0C85, "ma"}, {0x0C82, 0x0C86, "ma"},
    {0x0C82, 0x0C87, "mi"}, {0x0C82, 0x0C88, "mi"}, {0x0C82, 0x0C89, "mu"}, {0x0C82, 0x0C8A, "mu"},
    {0x0C82, 0x0C8B, "mr"}, {0x0C82, 0x0C8C, "ml"}, {0x0C82, 0x0C8E, "me"}, {0x0C82, 0x0C8F, "me"},
    {0x0C82, 0x0C90, "mai"}, {0x0C82, 0x0C92, "mo"}, {0x0C82, 0x0C93, "mo"}, {0x0C82, 0x0C94, "mau"},
    {0x0C82, 0x0C95, "nka"}, {0x0C82, 0x0C96, "nkha"}, {0x0C82, 0x0C97, "nga"}, {0x0C82, 0x0C98, "ngha"},
    {0x0C82, 0x0C99, "nna"}, {0x0C82, 0x0C9A, "nca"}, {0x0C82, 0x0C9B, "ncha"}, {0x0C82, 0x0C9C, "nja"},
    {0x0C82, 0x0C9D, "njha"}, {0x0C82, 0x0C9E, "nna"}, {0x0C82, 0x0C9F, "nta"}, {0x0C82, 0x0CA0, "ntha"},
    {0x0C82, 0x0CA1, "nda"}, {0x0C82, 0x0CA2, "ndha"}, {0x0C82, 0x0CA3, "nna"}, {0x0C82, 0x0CA4, "nta"},
    {0x0C82, 0x0CA5, "ntha"}, {0x0C82, 0x0CA6, "nda"}, {0x0C82, 0x0CA7, "ndha"}, {0x0C82, 0x0CA8, "nna"},
    {0x0C82, 0x0CAA, "mpa"}, {0x0C82, 0x0CAB, "mpha"}, {0x0C82, 0x0CAC, "mba"}, {0x0C82, 0x0CAD, "mbha"},
    {0x0C82, 0x0CAE, "mma"}, {0x0C82, 0x0CAF, "nya"}, {0x0C82, 0x0CB0, "nra"}, {0x0C82, 0x0CB1, "mra"},
    {0x0C82, 0x0CB2, "nla"}, {0x0C82, 0x0CB3, "nla"}, {0x0C82, 0x0CB5, "nva"}, {0x0C82, 0x0CB6, "nsa"},
    {0x0C82, 0x0CB7, "nsa"}, {0x0C82, 0x0CB8, "nsa"}, {0x0C82, 0x0CB9, "nha"}, {0x0C82, 0x0CBD, "m"},
    {0x0C82, 0x0CDE, "mla"}, {0x0C82, 0x0CE0, "mr"}, {0x0C82, 0x0CE1, "ml"}, {0x0C82, 0x0CE6, "m0"},
    {0x0C82, 0x0CE7, "m1"}, {0x0C82, 0x0CE8, "m2"}, {0x0C82, 0x0CE9, "m3"}, {0x0C82, 0x0CEA, "m4"},
    {0x0C82, 0x0CEB, "m5"}, {0x0C82, 0x0CEC, "m6"}, {0x0C82, 0x0CED, "m7"}, {0x0C82, 0x0CEE, "m8"},
    {0x0C82, 0x0CEF, "m9"}, {0x0C83, 0x0C85, "ha"}, {0x0C83, 0x0C86, "ha"}, {0x0C83, 0x0C87, "hi"},
    {0x0C83, 0x0C88, "hi"}, {0x0C83, 0x0C89, "hu"}, {0x0C83, 0x0C8A, "hu"}, {0x0C83, 0x0C8B, "hr"},
    {0x0C83, 0x0C8C, "hl"}, {0x0C83, 0x0C8E, "he"}, {0x0C83, 0x0C8F, "he"}, {0x0C83, 0x0C90, "hai"},
    {0x0C83, 0x0C92, "ho"}, {0x0C83, 0x0C93, "ho"}, {0x0C83, 0x0C94, "hau"}, {0x0C83, 0x0C95, "hka"},
    {0x0C83, 0x0C96, "hkha"}, {0x0C83, 0x0C97, "hga"}, {0x0C83, 0x0C98, "hgha"}, {0x0C83, 0x0C99, "hna"},
    {0x0C83, 0x0C9A, "hca"}, {0x0C83, 0x0C9B, "hcha"}, {0x0C83, 0x0C9C, "hja"}, {0x0C83, 0x0C9D, "hjha"},
    {0x0C83, 0x0C9E, "hna"}, {0x0C83, 0x0C9F, "hta"}, {0x0C83, 0x0CA0, "htha"}, {0x0C83, 0x0CA1, "hda"},
    {0x0C83, 0x0CA2, "hdha"}, {0x0C83, 0x0CA3, "hna"}, {0x0C83, 0x0CA4, "hta"}, {0x0C83, 0x0CA5, "htha"},
    {0x0C83, 0x0CA6, "hda"}, {0x0C83, 0x0CA7, "hdha"}, {0x0C83, 0x0CA8, "hna"}, {0x0C83, 0x0CAA, "hpa"},
    {0x0C83, 0x0CAB, "hpha"}, {0x0C83, 0x0CAC, "hba"}, {0x0C83, 0x0CAD, "hbha"}, {0x0C83, 0x0CAE, "hma"},
    {0x0C83, 0x0CAF, "hya"}, {0x0C83, 0x0CB0, "hra"}, {0x0C83, 0x0CB1, "hra"}, {0x0C83, 0x0CB2, "hla"},
    {0x0C83, 0x0CB3, "hla"}, {0x0C83, 0x0CB5, "hva"}, {0x0C83, 0x0CB6, "hsa"}, {0x0C83, 0x0CB7, "hsa"},
    {0x0C83, 0x0CB8, "hsa"}, {0x0C83, 0x0CB9, "hha"}, {0x0C83, 0x0CBD, "h"}, {0x0C83, 0x0CDE, "hla"},
    {0x0C83, 0x0CE0, "hr"}, {0x0C83, 0x0CE1, "hl"}, {0x0C83, 0x0CE6, "h0"}, {0x0C83, 0x0CE7, "h1"},
    {0x0C83, 0x0CE8, "h2"}, {0x0C83, 0x0CE9, "h3"}, {0x0C83, 0x0CEA, "h4"}, {0x0C83, 0x0CEB, "h5"},
    {0x0C83, 0x0CEC, "h6"}, {0x0C83, 0x0CED, "h7"}, {0x0C83, 0x0CEE, "h8"}, {0x0C83, 0x0CEF, "h9"},
    {0x0C85, 0x0C82, "am"}, {0x0C85, 0x0C83, "ah"}, {0x0C85, 0x0CD5, "a"}, {0x0C85, 0x0CD6, "a"},
    {0x0C86, 0x0C82, "am"}, {0x0C86, 0x0C83, "ah"}, {0x0C86, 0x0CD5, "a"}, {0x0C86, 0x0CD6, "a"},
    {0x0C87, 0x0C82, "im"}, {0x0C87, 0x0C83, "ih"}, {0x0C87, 0x0CD5, "i"}, {0x0C87, 0x0CD6, "i"},
    {0x0C88, 0x0C82, "im"}, {0x0C88, 0x0C83, "ih"}, {0x0C88, 0x0CD5, "i"}, {0x0C88, 0x0CD6, "i"},
    {0x0C89, 0x0C82, "um"}, {0x0C89, 0x0C83, "uh"}, {0x0C89, 0x0CD5, "u"}, {0x0C89, 0x0CD6, "u"},
    {0x0C8A, 0x0C82, "um"}, {0x0C8A, 0x0C83, "uh"}, {0x0C8A, 0x0CD5, "u"}, {0x0C8A, 0x0CD6, "u"},
    {0x0C8B, 0x0C82, "rm"}, {0x0C8B, 0x0C83, "rh"}, {0x0C8B, 0x0CD5, "r"}, {0x0C8B, 0x0CD6, "r"},
    {0x0C8C, 0x0C82, "lm"}, {0x0C8C, 0x0C83, "lh"}, {0x0C8C, 0x0CD5, "l"}, {0x0C8C, 0x0CD6, "l"},
    {0x0C8E, 0x0C82, "em"}, {0x0C8E, 0x0C83, "eh"}, {0x0C8E, 0x0CD5, "e"}, {0x0C8E, 0x0CD6, "e"},
    {0x0C8F, 0x0C82, "em"}, {0x0C8F, 0x0C83, "eh"}, {0x0C8F, 0x0CD5, "e"}, {0x0C8F, 0x0CD6, "e"},
    {0x0C90, 0x0C82, "aim"}, {0x0C90, 0x0C83, "aih"}, {0x0C90, 0x0CD5, "ai"}, {0x0C90, 0x0CD6, "ai"},
    {0x0C92, 0x0C82, "om"}, {0x0C92, 0x0C83, "oh"}, {0x0C92, 0x0CD5, "o"}, {0x0C92, 0x0CD6, "o"},
    {0x0C93, 0x0C82, "om"}, {0x0C93, 0x0C83, "oh"}, {0x0C93, 0x0CD5, "o"}, {0x0C93, 0x0CD6, "o"},
    {0x0C94, 0x0C82, "aum"}, {0x0C94, 0x0C83, "auh"}, {0x0C94, 0x0CD5, "au"}, {0x0C94, 0x0CD6, "au"},
    {0x0C95, 0x0CBC, "qa"}, {0x0C9C, 0x0CBC, "za"}, {0x0CA1, 0x0CBC, "ra"}, {0x0CA2, 0x0CBC, "rha"},
    {0x0CAB, 0x0CBC, "fa"}, {0x0CD5, 0x0C85, "a"}, {0x0CD5, 0x0C86, "a"}, {0x0CD5, 0x0C87, "i"},
    {0x0CD5, 0x0C88, "i"}, {0x0CD5, 0x0C89, "u"}, {0x0CD5, 0x0C8A, "u"}, {0x0CD5, 0x0C8B, "r"},
    {0x0CD5, 0x0C8C, "l"}, {0x0CD5, 0x0C8E, "e"}, {0x0CD5, 0x0C8F, "e"}, {0x0CD5, 0x0C90, "ai"},
    {0x0CD5, 0x0C92, "o"}, {0x0CD5, 0x0C93, "o"}, {0x0CD5, 0x0C94, "au"}, {0x0CD5, 0x0C95, "ka"},
    {0x0CD5, 0x0C96, "kha"}, {0x0CD5, 0x0C97, "ga"}, {0x0CD5, 0x0C98, "gha"}, {0x0CD5, 0x0C99, "na"},
    {0x0CD5, 0x0C9A, "ca"}, {0x0CD5, 0x0C9B, "cha"}, {0x0CD5, 0x0C9C, "ja"}, {0x0CD5, 0x0C9D, "jha"},
    {0x0CD5, 0x0C9E, "na"}, {0x0CD5, 0x0C9F, "ta"}, {0x0CD5, 0x0CA0, "tha"}, {0x0CD5, 0x0CA1, "da"},
    {0x0CD5, 0x0CA2, "dha"}, {0x0CD5, 0x0CA3, "na"}, {0x0CD5, 0x0CA4, "ta"}, {0x0CD5, 0x0CA5, "tha"},
    {0x0CD5, 0x0CA6, "da"}, {0x0CD5, 0x0CA7, "dha"}, {0x0CD5, 0x0CA8, "na"}, {0x0CD5, 0x0CAA, "pa"},
    {0x0CD5, 0x0CAB, "pha"}, {0x0CD5, 0x0CAC, "ba"}, {0x0CD5, 0x0CAD, "bha"}, {0x0CD5, 0x0CAE, "ma"},
    {0x0CD5, 0x0CAF, "ya"}, {0x0CD5, 0x0CB0, "ra"}, {0x0CD5, 0x0CB1, "ra"}, {0x0CD5, 0x0CB2, "la"},
    {0x0CD5, 0x0CB3, "la"}, {0x0CD5, 0x0CB5, "va"}, {0x0CD5, 0x0CB6, "sa"}, {0x0CD5, 0x0CB7, "sa"},
    {0x0CD5, 0x0CB8, "sa"}, {0x0CD5, 0x0CB9, "ha"}, {0x0CD5, 0x0CDE, "la"}, {0x0CD5, 0x0CE0, "r"},
    {0x0CD5, 0x0CE1, "l"}, {0x0CD5, 0x0CE6, "0"}, {0x0CD5, 0x0CE7, "1"}, {0x0CD5, 0x0CE8, "2"},
    {0x0CD5, 0x0CE9, "3"}, {0x0CD5, 0x0CEA, "4"}, {0x0CD5, 0x0CEB, "5"}, {0x0CD5, 0x0CEC, "6"},
    {0x0CD5, 0x0CED, "7"}, {0x0CD5, 0x0CEE, "8"}, {0x0CD5, 0x0CEF, "9"}, {0x0CD6, 0x0C85, "a"},
    {0x0CD6, 0x0C86, "a"}, {0x0CD6, 0x0C87, "i"}, {0x0CD6, 0x0C88, "i"}, {0x0CD6, 0x0C89, "u"},
    {0x0CD6, 0x0C8A, "u"}, {0x0CD6, 0x0C8B, "r"}, {0x0CD6, 0x0C8C, "l"}, {0x0CD6, 0x0C8E, "e"},
    {0x0CD6, 0x0C8F, "e"}, {0x0CD6, 0x0C90, "ai"}, {0x0CD6, 0x0C92, "o"}, {0x0CD6, 0x0C93, "o"},
    {0x0CD6, 0x0C94, "au"}, {0x0CD6, 0x0C95, "ka"}, {0x0CD6, 0x0C96, "kha"}, {0x0CD6, 0x0C97, "ga"},
    {0x0CD6, 0x0C98, "gha"}, {0x0CD6, 0x0C99, "na"}, {0x0CD6, 0x0C9A, "ca"}, {0x0CD6, 0x0C9B, "cha"},
    {0x0CD6, 0x0C9C, "ja"}, {0x0CD6, 0x0C9D, "jha"}, {0x0CD6, 0x0C9E, "na"}, {0x0CD6, 0x0C9F, "ta"},
    {0x0CD6, 0x0CA0, "tha"}, {0x0CD6, 0x0CA1, "da"}, {0x0CD6, 0x0CA2, "dha"}, {0x0CD6, 0x0CA3, "na"},
    {0x0CD6, 0x0CA4, "ta"}, {0x0CD6, 0x0CA5, "tha"}, {0x0CD6, 0x0CA6, "da"}, {0x0CD6, 0x0CA7, "dha"},
    {0x0CD6, 0x0CA8, "na"}, {0x0CD6, 0x0CAA, "pa"}, {0x0CD6, 0x0CAB, "pha"}, {0x0CD6, 0x0CAC, "ba"},
    {0x0CD6, 0x0CAD, "bha"}, {0x0CD6, 0x0CAE, "ma"}, {0x0CD6, 0x0CAF, "ya"}, {0x0CD6, 0x0CB0, "ra"},
    {0x0CD6, 0x0CB1, "ra"}, {0x0CD6, 0x0CB2, "la"}, {0x0CD6, 0x0CB3, "la"}, {0x0CD6, 0x0CB5, "va"},
    {0x0CD6, 0x0CB6, "sa"}, {0x0CD6, 0x0CB7, "sa"}, {0x0CD6, 0x0CB8, "sa"}, {0x0CD6, 0x0CB9, "ha"},
    {0x0CD6, 0x0CDE, "la"}, {0x0CD6, 0x0CE0, "r"}, {0x0CD6, 0x0CE1, "l"}, {0x0CD6, 0x0CE6, "0"},
    {0x0CD6, 0x0CE7, "1"}, {0x0CD6, 0x0CE8, "2"}, {0x0CD6, 0x0CE9, "3"}, {0x0CD6, 0x0CEA, "4"},
    {0x0CD6, 0x0CEB, "5"}, {0x0CD6, 0x0CEC, "6"}, {0x0CD6, 0x0CED, "7"}, {0x0CD6, 0x0CEE, "8"},
    {0x0CD6, 0x0CEF, "9"}, {0x0CE0, 0x0C82, "rm"}, {0x0CE0, 0x0C83, "rh"}, {0x0CE0, 0x0CD5, "r"},
    {0x0CE0, 0x0CD6, "r"}, {0x0CE1, 0x0C82, "lm"}, {0x0CE1, 0x0C83, "lh"}, {0x0CE1, 0x0CD5, "l"},
    {0x0CE1, 0x0CD6, "l"}, {0x0D02, 0x0D05, "ma"}, {0x0D02, 0x0D06, "ma"}, {0x0D02, 0x0D07, "mi"},
    {0x0D02, 0x0D08, "mi"}, {0x0D02, 0x0D09, "mu"}, {0x0D02, 0x0D0A, "mu"}, {0x0D02, 0x0D0B, "mr"},
    {0x0D02, 0x0D0C, "ml"}, {0x0D02, 0x0D0E, "me"}, {0x0D02, 0x0D0F, "me"}, {0x0D02, 0x0D10, "mai"},
    {0x0D02, 0x0D12, "mo"}, {0x0D02, 0x0D13, "mo"}, {0x0D02, 0x0D14, "mau"}, {0x0D02, 0x0D15, "nka"},
    {0x0D02, 0x0D16, "nkha"}, {0x0D02, 0x0D17, "nga"}, {0x0D02, 0x0D18, "ngha"}, {0x0D02, 0x0D19, "nna"},
    {0x0D02, 0x0D1A, "nca"}, {0x0D02, 0x0D1B, "ncha"}, {0x0D02, 0x0D1C, "nja"}, {0x0D02, 0x0D1D, "njha"},
    {0x0D02, 0x0D1E, "nna"}, {0x0D02, 0x0D1F, "nta"}, {0x0D02, 0x0D20, "ntha"}, {0x0D02, 0x0D21, "nda"},
    {0x0D02, 0x0D22, "ndha"}, {0x0D02, 0x0D23, "nna"}, {0x0D02, 0x0D24, "nta"}, {0x0D02, 0x0D25, "ntha"},
    {0x0D02, 0x0D26, "nda"}, {0x0D02, 0x0D27, "ndha"}, {0x0D02, 0x0D28, "nna"}, {0x0D02, 0x0D2A, "mpa"},
    {0x0D02, 0x0D2B, "mpha"}, {0x0D02, 0x0D2C, "mba"}, {0x0D02, 0x0D2D, "mbha"}, {0x0D02, 0x0D2E, "mma"},
    {0x0D02, 0x0D2F, "nya"}, {0x0D02, 0x0D30, "nra"}, {0x0D02, 0x0D31, "mra"}, {0x0D02, 0x0D32, "nla"},
    {0x0D02, 0x0D33, "nla"}, {0x0D02, 0x0D34, "mla"}, {0x0D02, 0x0D35, "nva"}, {0x0D02, 0x0D36, "nsa"},
    {0x0D02, 0x0D37, "nsa"}, {0x0D02, 0x0D38, "nsa"}, {0x0D02, 0x0D39, "nha"}, {0x0D02, 0x0D60, "mr"},
    {0x0D02, 0x0D61, "ml"}, {0x0D02, 0x0D66, "m0"}, {0x0D02, 0x0D67, "m1"}, {0x0D02, 0x0D68, "m2"},
    {0x0D02, 0x0D69, "m3"}, {0x0D02, 0x0D6A, "m4"}, {0x0D02, 0x0D6B, "m5"}, {0x0D02, 0x0D6C, "m6"},
    {0x0D02, 0x0D6D, "m7"}, {0x0D02, 0x0D6E, "m8"}, {0x0D02, 0x0D6F, "m9"}, {0x0D03, 0x0D05, "ha"},
    {0x0D03, 0x0D06, "ha"}, {0x0D03, 0x0D07, "hi"}, {0x0D03, 0x0D08, "hi"}, {0x0D03, 0x0D09, "hu"},
    {0x0D03, 0x0D0A, "hu"}, {0x0D03, 0x0D0B, "hr"}, {0x0D03, 0x0D0C, "hl"}, {0x0D03, 0x0D0E, "he"},
    {0x0D03, 0x0D0F, "he"}, {0x0D03, 0x0D10, "hai"}, {0x0D03, 0x0D12, "ho"}, {0x0D03, 0x0D13, "ho"},
    {0x0D03, 0x0D14, "hau"}, {0x0D03, 0x0D15, "hka"}, {0x0D03, 0x0D16, "hkha"}, {0x0D03, 0x0D17, "hga"},
    {0x0D03, 0x0D18, "hgha"}, {0x0D03, 0x0D19, "hna"}, {0x0D03, 0x0D1A, "hca"}, {0x0D03, 0x0D1B, "hcha"},
    {0x0D03, 0x0D1C, "hja"}, {0x0D03, 0x0D1D, "hjha"}, {0x0D03, 0x0D1E, "hna"}, {0x0D03, 0x0D1F, "hta"},
    {0x0D03, 0x0D20, "htha"}, {0x0D03, 0x0D21, "hda"}, {0x0D03, 0x0D22, "hdha"}, {0x0D03, 0x0D23, "hna"},
    {0x0D03, 0x0D24, "hta"}, {0x0D03, 0x0D25, "htha"}, {0x0D03, 0x0D26, "hda"}, {0x0D03, 0x0D27, "hdha"},
    {0x0D03, 0x0D28, "hna"}, {0x0D03, 0x0D2A, "hpa"}, {0x0D03, 0x0D2B, "hpha"}, {0x0D03, 0x0D2C, "hba"},
    {0x0D03, 0x0D2D, "hbha"}, {0x0D03, 0x0D2E, "hma"}, {0x0D03, 0x0D2F, "hya"}, {0x0D03, 0x0D30, "hra"},
    {0x0D03, 0x0D31, "hra"}, {0x0D03, 0x0D32, "hla"}, {0x0D03, 0x0D33, "hla"}, {0x0D03, 0x0D34, "hla"},
    {0x0D03, 0x0D35, "hva"}, {0x0D03, 0x0D36, "hsa"}, {0x0D03, 0x0D37, "hsa"}, {0x0D03, 0x0D38, "hsa"},
    {0x0D03, 0x0D39, "hha"}, {0x0D03, 0x0D60, "hr"}, {0x0D03, 0x0D61, "hl"}, {0x0D03, 0x0D66, "h0"},
    {0x0D03, 0x0D67, "h1"}, {0x0D03, 0x0D68, "h2"}, {0x0D03, 0x0D69, "h3"}, {0x0D03, 0x0D6A, "h4"},
    {0x0D03, 0x0D6B, "h5"}, {0x0D03, 0x0D6C, "h6"}, {0x0D03, 0x0D6D, "h7"}, {0x0D03, 0x0D6E, "h8"},
    {0x0D03, 0x0D6F, "h9"}, {0x0D05, 0x0D02, "am"}, {0x0D05, 0x0D03, "ah"}, {0x0D05, 0x0D57, "a"},
    {0x0D06, 0x0D02, "am"}, {0x0D06, 0x0D03, "ah"}, {0x0D06, 0x0D57, "a"}, {0x0D07, 0x0D02, "im"},
    {0x0D07, 0x0D03, "ih"}, {0x0D07, 0x0D57, "i"}, {0x0D08, 0x0D02, "im"}, {0x0D08, 0x0D03, "ih"},
    {0x0D08, 0x0D57, "i"}, {0x0D09, 0x0D02, "um"}, {0x0D09, 0x0D03, "uh"}, {0x0D09, 0x0D57, "u"},
    {0x0D0A, 0x0D02, "um"}, {0x0D0A, 0x0D03, "uh"}, {0x0D0A, 0x0D57, "u"}, {0x0D0B, 0x0D02, "rm"},
    {0x0D0B, 0x0D03, "rh"}, {0x0D0B, 0x0D57, "r"}, {0x0D0C, 0x0D02, "lm"}, {0x0D0C, 0x0D03, "lh"},
    {0x0D0C, 0x0D57, "l"}, {0x0D0E, 0x0D02, "em"}, {0x0D0E, 0x0D03, "eh"}, {0x0D0E, 0x0D57, "e"},
    {0x0D0F, 0x0D02, "em"}, {0x0D0F, 0x0D03, "eh"}, {0x0D0F, 0x0D57, "e"}, {0x0D10, 0x0D02, "aim"},
    {0x0D10, 0x0D03, "aih"}, {0x0D10, 0x0D57, "ai"}, {0x0D12, 0x0D02, "om"}, {0x0D12, 0x0D03, "oh"},
    {0x0D12, 0x0D57, "o"}, {0x0D13, 0x0D02, "om"}, {0x0D13, 0x0D03, "oh"}, {0x0D13, 0x0D57, "o"},
    {0x0D14, 0x0D02, "aum"}, {0x0D14, 0x0D03, "auh"}, {0x0D14, 0x0D57, "au"}, {0x0D57, 0x0D05, "a"},
    {0x0D57, 0x0D06, "a"}, {0x0D57, 0x0D07, "i"}, {0x0D57, 0x0D08, "i"}, {0x0D57, 0x0D09, "u"},
    {0x0D57, 0x0D0A, "u"}, {0x0D57, 0x0D0B, "r"}, {0x0D57, 0x0D0C, "l"}, {0x0D57, 0x0D0E, "e"},
    {0x0D57, 0x0D0F, "e"}, {0x0D57, 0x0D10, "ai"}, {0x0D57, 0x0D12, "o"}, {0x0D57, 0x0D13, "o"},
    {0x0D57, 0x0D14, "au"}, {0x0D57, 0x0D15, "ka"}, {0x0D57, 0x0D16, "kha"}, {0x0D57, 0x0D17, "ga"},
    {0x0D57, 0x0D18, "gha"}, {0x0D57, 0x0D19, "na"}, {0x0D57, 0x0D1A, "ca"}, {0x0D57, 0x0D1B, "cha"},
    {0x0D57, 0x0D1C, "ja"}, {0x0D57, 0x0D1D, "jha"}, {0x0D57, 0x0D1E, "na"}, {0x0D57, 0x0D1F, "ta"},
    {0x0D57, 0x0D20, "tha"}, {0x0D57, 0x0D21, "da"}, {0x0D57, 0x0D22, "dha"}, {0x0D57, 0x0D23, "na"},
    {0x0D57, 0x0D24, "ta"}, {0x0D57, 0x0D25, "tha"}, {0x0D57, 0x0D26, "da"}, {0x0D57, 0x0D27, "dha"},
    {0x0D57, 0x0D28, "na"}, {0x0D57, 0x0D2A, "pa"}, {0x0D57, 0x0D2B, "pha"}, {0x0D57, 0x0D2C, "ba"},
    {0x0D57, 0x0D2D, "bha"}, {0x0D57, 0x0D2E, "ma"}, {0x0D57, 0x0D2F, "ya"}, {0x0D57, 0x0D30, "ra"},
    {0x0D57, 0x0D31, "ra"}, {0x0D57, 0x0D32, "la"}, {0x0D57, 0x0D33, "la"}, {0x0D57, 0x0D34, "la"},
    {0x0D57, 0x0D35, "va"}, {0x0D57, 0x0D36, "sa"}, {0x0D57, 0x0D37, "sa"}, {0x0D57, 0x0D38, "sa"},
    {0x0D57, 0x0D39, "ha"}, {0x0D57, 0x0D60, "r"}, {0x0D57, 0x0D61, "l"}, {0x0D57, 0x0D66, "0"},
    {0x0D57, 0x0D67, "1"}, {0x0D57, 0x0D68, "2"}, {0x0D57, 0x0D69, "3"}, {0x0D57, 0x0D6A, "4"},
    {0x0D57, 0x0D6B, "5"}, {0x0D57, 0x0D6C, "6"}, {0x0D57, 0x0D6D, "7"}, {0x0D57, 0x0D6E, "8"},
    {0x0D57, 0x0D6F, "9"}, {0x0D60, 0x0D02, "rm"}, {0x0D60, 0x0D03, "rh"}, {0x0D60, 0x0D57, "r"},
    {0x0D61, 0x0D02, "lm"}, {0x0D61, 0x0D03, "lh"}, {0x0D61, 0x0D57, "l"}, {0x0E01, 0x0E05, "kk'h"},
    {0x0E01, 0x0E12, "kt'h"}, {0x0E01, 0x0E29, "ks'"}, {0x0E02, 0x0E05, "khk'h"}, {0x0E02, 0x0E12, "kht'h"},
    {0x0E02, 0x0E29, "khs'"}, {0x0E03, 0x0E05, "khk'h"}, {0x0E03, 0x0E12, "kht'h"}, {0x0E03, 0x0E29, "khs'"},
    {0x0E04, 0x0E05, "khk'h"}, {0x0E04, 0x0E12, "kht'h"}, {0x0E04, 0x0E29, "khs'"}, {0x0E05, 0x0E01, "k'hk"},
    {0x0E05, 0x0E02, "k'hkh"}, {0x0E05, 0x0E03, "k'hkh"}, {0x0E05, 0x0E04, "k'hkh"}, {0x0E05, 0x0E05, "k'hk'h"},
    {0x0E05, 0x0E06, "k'hkh"}, {0x0E05, 0x0E07, "k'hng"}, {0x0E05, 0x0E08, "k'hc"}, {0x0E05, 0x0E09, "k'hch"},
    {0x0E05, 0x0E0A, "k'hch"}, {0x0E05, 0x0E0B, "k'hs"}, {0x0E05, 0x0E0C, "k'hch"}, {0x0E05, 0x0E0D, "k'hy"},
    {0x0E05, 0x0E0E, "k'hd"}, {0x0E05, 0x0E0F, "k'ht"}, {0x0E05, 0x0E10, "k'hth"}, {0x0E05, 0x0E11, "k'hth"},
    {0x0E05, 0x0E12, "k'ht'h"}, {0x0E05, 0x0E13, "k'hn"}, {0x0E05, 0x0E14, "k'hd"}, {0x0E05, 0x0E15, "k'ht"},
    {0x0E05, 0x0E16, "k'hth"}, {0x0E05, 0x0E17, "k'hth"}, {0x0E05, 0x0E18, "k'hth"}, {0x0E05, 0x0E19, "k'hn"},
    {0x0E05, 0x0E1A, "k'hb"}, {0x0E05, 0x0E1B, "k'hp"}, {0x0E05, 0x0E1C, "k'hph"}, {0x0E05, 0x0E1D, "k'hf"},
    {0x0E05, 0x0E1E, "k'hph"}, {0x0E05, 0x0E1F, "k'hf"}, {0x0E05, 0x0E20, "k'hph"}, {0x0E05, 0x0E21, "k'hm"},
    {0x0E05, 0x0E22, "k'hy"}, {0x0E05, 0x0E23, "k'hr"}, {0x0E05, 0x0E24, "k'hv"}, {0x0E05, 0x0E25, "k'hl"},
    {0x0E05, 0x0E26, "k'hl"}, {0x0E05, 0x0E27, "k'hw"}, {0x0E05, 0x0E28, "k'hs"}, {0x0E05, 0x0E29, "k'hs'"},
    {0x0E05, 0x0E2A, "k'hs"}, {0x0E05, 0x0E2B, "k'hh"}, {0x0E05, 0x0E2C, "k'hl"}, {0x0E05, 0x0E2D, "k'hx"},
    {0x0E05, 0x0E2E, "k'hh"}, {0x0E05, 0x0E30, "k'ha"}, {0x0E05, 0x0E31, "k'ha"}, {0x0E05, 0x0E32, "k'ha"},
    {0x0E05, 0x0E33, "k'ha"}, {0x0E05, 0x0E34, "k'hi"}, {0x0E05, 0x0E35, "k'hi"}, {0x0E05, 0x0E36, "k'hu"},
    {0x0E05, 0x0E37, "k'hu"}, {0x0E05, 0x0E38, "k'hu"}, {0x0E05, 0x0E39, "k'hu"}, {0x0E05, 0x0E40, "k'he"},
    {0x0E05, 0x0E41, "k'hae"}, {0x0E05, 0x0E42, "k'ho"}, {0x0E05, 0x0E43, "k'hi"}, {0x0E05, 0x0E44, "k'hi"},
    {0x0E05, 0x0E45, "k'hi"}, {0x0E05, 0x0E46, "k'h<<"}, {0x0E05, 0x0E47, "k'h"}, {0x0E05, 0x0E48, "k'h"},
    {0x0E05, 0x0E49, "k'h"}, {0x0E05, 0x0E4A, "k'h"}, {0x0E05, 0x0E4B, "k'h"}, {0x0E05, 0x0E4C, "k'h"},
    {0x0E05, 0x0E4D, "k'h"}, {0x0E05, 0x0E4E, "k'h~"}, {0x0E05, 0x0E50, "k'h0"}, {0x0E05, 0x0E51, "k'h1"},
    {0x0E05, 0x0E52, "k'h2"}, {0x0E05, 0x0E53, "k'h3"}, {0x0E05, 0x0E54, "k'h4"}, {0x0E05, 0x0E55, "k'h5"},
    {0x0E05, 0x0E56, "k'h6"}, {0x0E05, 0x0E57, "k'h7"}, {0x0E05, 0x0E58, "k'h8"}, {0x0E05, 0x0E59, "k'h9"},
    {0x0E05, 0x0E5A, "k'h||"}, {0x0E06, 0x0E05, "khk'h"}, {0x0E06, 0x0E12, "kht'h"}, {0x0E06, 0x0E29, "khs'"},
    {0x0E07, 0x0E05, "ngk'h"}, {0x0E07, 0x0E12, "ngt'h"}, {0x0E07, 0x0E29, "ngs'"}, {0x0E08, 0x0E05, "ck'h"},
    {0x0E08, 0x0E12, "ct'h"}, {0x0E08, 0x0E29, "cs'"}, {0x0E09, 0x0E05, "chk'h"}, {0x0E09, 0x0E12, "cht'h"},
    {0x0E09, 0x0E29, "chs'"}, {0x0E0A, 0x0E05, "chk'h"}, {0x0E0A, 0x0E12, "cht'h"}, {0x0E0A, 0x0E29, "chs'"},
    {0x0E0B, 0x0E05, "sk'h"}, {0x0E0B, 0x0E12, "st'h"}, {0x0E0B, 0x0E29, "ss'"}, {0x0E0C, 0x0E05, "chk'h"},
    {0x0E0C, 0x0E12, "cht'h"}, {0x0E0C, 0x0E29, "chs'"}, {0x0E0D, 0x0E05, "yk'h"}, {0x0E0D, 0x0E12, "yt'h"},
    {0x0E0D, 0x0E29, "ys'"}, {0x0E0E, 0x0E05, "dk'h"}, {0x0E0E, 0x0E12, "dt'h"}, {0x0E0E, 0x0E29, "ds'"},
    {0x0E0F, 0x0E05, "tk'h"}, {0x0E0F, 0x0E12, "tt'h"}, {0x0E0F, 0x0E29, "ts'"}, {0x0E10, 0x0E05, "thk'h"},
    {0x0E10, 0x0E12, "tht'h"}, {0x0E10, 0x0E29, "ths'"}, {0x0E11, 0x0E05, "thk'h"}, {0x0E11, 0x0E12, "tht'h"},
    {0x0E11, 0x0E29, "ths'"}, {0x0E12, 0x0E01, "t'hk"}, {0x0E12, 0x0E02, "t'hkh"}, {0x0E12, 0x0E03, "t'hkh"},
    {0x0E12, 0x0E04, "t'hkh"}, {0x0E12, 0x0E05, "t'hk'h"}, {0x0E12, 0x0E06, "t'hkh"}, {0x0E12, 0x0E07, "t'hng"},
    {0x0E12, 0x0E08, "t'hc"}, {0x0E12, 0x0E09, "t'hch"}, {0x0E12, 0x0E0A, "t'hch"}, {0x0E12, 0x0E0B, "t'hs"},
    {0x0E12, 0x0E0C, "t'hch"}, {0x0E12, 0x0E0D, "t'hy"}, {0x0E12, 0x0E0E, "t'hd"}, {0x0E12, 0x0E0F, "t'ht"},
    {0x0E12, 0x0E10, "t'hth"}, {0x0E12, 0x0E11, "t'hth"}, {0x0E12, 0x0E12, "t'ht'h"}, {0x0E12, 0x0E13, "t'hn"},
    {0x0E12, 0x0E14, "t'hd"}, {0x0E12, 0x0E15, "t'ht"}, {0x0E12, 0x0E16, "t'hth"}, {0x0E12, 0x0E17, "t'hth"},
    {0x0E12, 0x0E18, "t'hth"}, {0x0E12, 0x0E19, "t'hn"}, {0x0E12, 0x0E1A, "t'hb"}, {0x0E12, 0x0E1B, "t'hp"},
    {0x0E12, 0x0E1C, "t'hph"}, {0x0E12, 0x0E1D, "t'hf"}, {0x0E12, 0x0E1E, "t'hph"}, {0x0E12, 0x0E1F, "t'hf"},
    {0x0E12, 0x0E20, "t'hph"}, {0x0E12, 0x0E21, "t'hm"}, {0x0E12, 0x0E22, "t'hy"}, {0x0E12, 0x0E23, "t'hr"},
    {0x0E12, 0x0E24, "t'hv"}, {0x0E12, 0x0E25, "t'hl"}, {0x0E12, 0x0E26, "t'hl"}, {0x0E12, 0x0E27, "t'hw"},
    {0x0E12, 0x0E28, "t'hs"}, {0x0E12, 0x0E29, "t'hs'"}, {0x0E12, 0x0E2A, "t'hs"}, {0x0E12, 0x0E2B, "t'hh"},
    {0x0E12, 0x0E2C, "t'hl"}, {0x0E12, 0x0E2D, "t'hx"}, {0x0E12, 0x0E2E, "t'hh"}, {0x0E12, 0x0E30, "t'ha"},
    {0x0E12, 0x0E31, "t'ha"}, {0x0E12, 0x0E32, "t'ha"}, {0x0E12, 0x0E33, "t'ha"}, {0x0E12, 0x0E34, "t'hi"},
    {0x0E12, 0x0E35, "t'hi"}, {0x0E12, 0x0E36, "t'hu"}, {0x0E12, 0x0E37, "t'hu"}, {0x0E12, 0x0E38, "t'hu"},
    {0x0E12, 0x0E39, "t'hu"}, {0x0E12, 0x0E40, "t'he"}, {0x0E12, 0x0E41, "t'hae"}, {0x0E12, 0x0E42, "t'ho"},
    {0x0E12, 0x0E43, "t'hi"}, {0x0E12, 0x0E44, "t'hi"}, {0x0E12, 0x0E45, "t'hi"}, {0x0E12, 0x0E46, "t'h<<"},
    {0x0E12, 0x0E47, "t'h"}, {0x0E12, 0x0E48, "t'h"}, {0x0E12, 0x0E49, "t'h"}, {0x0E12, 0x0E4A, "t'h"},
    {0x0E12, 0x0E4B, "t'h"}, {0x0E12, 0x0E4C, "t'h"}, {0x0E12, 0x0E4D, "t'h"}, {0x0E12, 0x0E4E, "t'h~"},
    {0x0E12, 0x0E50, "t'h0"}, {0x0E12, 0x0E51, "t'h1"}, {0x0E12, 0x0E52, "t'h2"}, {0x0E12, 0x0E53, "t'h3"},
    {0x0E12, 0x0E54, "t'h4"}, {0x0E12, 0x0E55, "t'h5"}, {0x0E12, 0x0E56, "t'h6"}, {0x0E12, 0x0E57, "t'h7"},
    {0x0E12, 0x0E58, "t'h8"}, {0x0E12, 0x0E59, "t'h9"}, {0x0E12, 0x0E5A, "t'h||"}, {0x0E13, 0x0E05, "nk'h"},
    {0x0E13, 0x0E12, "nt'h"}, {0x0E13, 0x0E29, "ns'"}, {0x0E14, 0x0E05, "dk'h"}, {0x0E14, 0x0E12, "dt'h"},
    {0x0E14, 0x0E29, "ds'"}, {0x0E15, 0x0E05, "tk'h"}, {0x0E15, 0x0E12, "tt'h"}, {0x0E15, 0x0E29, "ts'"},
    {0x0E16, 0x0E05, "thk'h"}, {0x0E16, 0x0E12, "tht'h"}, {0x0E16, 0x0E29, "ths'"}, {0x0E17, 0x0E05, "thk'h"},
    {0x0E17, 0x0E12, "tht'h"}, {0x0E17, 0x0E29, "ths'"}, {0x0E18, 0x0E05, "thk'h"}, {0x0E18, 0x0E12, "tht'h"},
    {0x0E18, 0x0E29, "ths'"}, {0x0E19, 0x0E05, "nk'h"}, {0x0E19, 0x0E12, "nt'h"}, {0x0E19, 0x0E29, "ns'"},
    {0x0E1A, 0x0E05, "bk'h"}, {0x0E1A, 0x0E12, "bt'h"}, {0x0E1A, 0x0E29, "bs'"}, {0x0E1B, 0x0E05, "pk'h"},
    {0x0E1B, 0x0E12, "pt'h"}, {0x0E1B, 0x0E29, "ps'"}, {0x0E1C, 0x0E05, "phk'h"}, {0x0E1C, 0x0E12, "pht'h"},
    {0x0E1C, 0x0E29, "phs'"}, {0x0E1D, 0x0E05, "fk'h"}, {0x0E1D, 0x0E12, "ft'h"}, {0x0E1D, 0x0E29, "fs'"},
    {0x0E1E, 0x0E05, "phk'h"}, {0x0E1E, 0x0E12, "pht'h"}, {0x0E1E, 0x0E29, "phs'"}, {0x0E1F, 0x0E05, "fk'h"},
    {0x0E1F, 0x0E12, "ft'h"}, {0x0E1F, 0x0E29, "fs'"}, {0x0E20, 0x0E05, "phk'h"}, {0x0E20, 0x0E12, "pht'h"},
    {0x0E20, 0x0E29, "phs'"}, {0x0E21, 0x0E05, "mk'h"}, {0x0E21, 0x0E12, "mt'h"}, {0x0E21, 0x0E29, "ms'"},
    {0x0E22, 0x0E05, "yk'h"}, {0x0E22, 0x0E12, "yt'h"}, {0x0E22, 0x0E29, "ys'"}, {0x0E23, 0x0E05, "rk'h"},
    {0x0E23, 0x0E12, "rt'h"}, {0x0E23, 0x0E29, "rs'"}, {0x0E24, 0x0E05, "vk'h"}, {0x0E24, 0x0E12, "vt'h"},
    {0x0E24, 0x0E29, "vs'"}, {0x0E25, 0x0E05, "lk'h"}, {0x0E25, 0x0E12, "lt'h"}, {0x0E25, 0x0E29, "ls'"},
    {0x0E26, 0x0E05, "lk'h"}, {0x0E26, 0x0E12, "lt'h"}, {0x0E26, 0x0E29, "ls'"}, {0x0E27, 0x0E05, "wk'h"},
    {0x0E27, 0x0E12, "wt'h"}, {0x0E27, 0x0E29, "ws'"}, {0x0E28, 0x0E05, "sk'h"}, {0x0E28, 0x0E12, "st'h"},
    {0x0E28, 0x0E29, "ss'"}, {0x0E29, 0x0E01, "s'k"}, {0x0E29, 0x0E02, "s'kh"}, {0x0E29, 0x0E03, "s'kh"},
    {0x0E29, 0x0E04, "s'kh"}, {0x0E29, 0x0E05, "s'k'h"}, {0x0E29, 0x0E06, "s'kh"}, {0x0E29, 0x0E07, "s'ng"},
    {0x0E29, 0x0E08, "s'c"}, {0x0E29, 0x0E09, "s'ch"}, {0x0E29, 0x0E0A, "s'ch"}, {0x0E29, 0x0E0B, "s's"},
    {0x0E29, 0x0E0C, "s'ch"}, {0x0E29, 0x0E0D, "s'y"}, {0x0E29, 0x0E0E, "s'd"}, {0x0E29, 0x0E0F, "s't"},
    {0x0E29, 0x0E10, "s'th"}, {0x0E29, 0x0E11, "s'th"}, {0x0E29, 0x0E12, "s't'h"}, {0x0E29, 0x0E13, "s'n"},
    {0x0E29, 0x0E14, "s'd"}, {0x0E29, 0x0E15, "s't"}, {0x0E29, 0x0E16, "s'th"}, {0x0E29, 0x0E17, "s'th"},
    {0x0E29, 0x0E18, "s'th"}, {0x0E29, 0x0E19, "s'n"}, {0x0E29, 0x0E1A, "s'b"}, {0x0E29, 0x0E1B, "s'p"},
    {0x0E29, 0x0E1C, "s'ph"}, {0x0E29, 0x0E1D, "s'f"}, {0x0E29, 0x0E1E, "s'ph"}, {0x0E29, 0x0E1F, "s'f"},
    {0x0E29, 0x0E20, "s'ph"}, {0x0E29, 0x0E21, "s'm"}, {0x0E29, 0x0E22, "s'y"}, {0x0E29, 0x0E23, "s'r"},
    {0x0E29, 0x0E24, "s'v"}, {0x0E29, 0x0E25, "s'l"}, {0x0E29, 0x0E26, "s'l"}, {0x0E29, 0x0E27, "s'w"},
    {0x0E29, 0x0E28, "s's"}, {0x0E29, 0x0E29, "s's'"}, {0x0E29, 0x0E2A, "s's"}, {0x0E29, 0x0E2B, "s'h"},
    {0x0E29, 0x0E2C, "s'l"}, {0x0E29, 0x0E2D, "s'x"}, {0x0E29, 0x0E2E, "s'h"}, {0x0E29, 0x0E30, "s'a"},
    {0x0E29, 0x0E31, "s'a"}, {0x0E29, 0x0E32, "s'a"}, {0x0E29, 0x0E33, "s'a"}, {0x0E29, 0x0E34, "s'i"},
    {0x0E29, 0x0E35, "s'i"}, {0x0E29, 0x0E36, "s'u"}, {0x0E29, 0x0E37, "s'u"}, {0x0E29, 0x0E38, "s'u"},
    {0x0E29, 0x0E39, "s'u"}, {0x0E29, 0x0E40, "s'e"}, {0x0E29, 0x0E41, "s'ae"}, {0x0E29, 0x0E42, "s'o"},
    {0x0E29, 0x0E43, "s'i"}, {0x0E29, 0x0E44, "s'i"}, {0x0E29, 0x0E45, "s'i"}, {0x0E29, 0x0E46, "s'<<"},
    {0x0E29, 0x0E4E, "s'~"}, {0x0E29, 0x0E50, "s'0"}, {0x0E29, 0x0E51, "s'1"}, {0x0E29, 0x0E52, "s'2"},
    {0x0E29, 0x0E53, "s'3"}, {0x0E29, 0x0E54, "s'4"}, {0x0E29, 0x0E55, "s'5"}, {0x0E29, 0x0E56, "s'6"},
    {0x0E29, 0x0E57, "s'7"}, {0x0E29, 0x0E58, "s'8"}, {0x0E29, 0x0E59, "s'9"}, {0x0E29, 0x0E5A, "s'||"},
    {0x0E2A, 0x0E05, "sk'h"}, {0x0E2A, 0x0E12, "st'h"}, {0x0E2A, 0x0E29, "ss'"}, {0x0E2B, 0x0E05, "hk'h"},
    {0x0E2B, 0x0E12, "ht'h"}, {0x0E2B, 0x0E29, "hs'"}, {0x0E2C, 0x0E05, "lk'h"}, {0x0E2C, 0x0E12, "lt'h"},
    {0x0E2C, 0x0E29, "ls'"}, {0x0E2D, 0x0E05, "xk'h"}, {0x0E2D, 0x0E12, "xt'h"}, {0x0E2D, 0x0E29, "xs'"},
    {0x0E2E, 0x0E05, "hk'h"}, {0x0E2E, 0x0E12, "ht'h"}, {0x0E2E, 0x0E29, "hs'"}, {0x0E30, 0x0E05, "ak'h"},
    {0x0E30, 0x0E12, "at'h"}, {0x0E30, 0x0E29, "as'"}, {0x0E31, 0x0E01, "a k"}, {0x0E31, 0x0E02, "a kh"},
    {0x0E31, 0x0E03, "a kh"}, {0x0E31, 0x0E04, "a kh"}, {0x0E31, 0x0E05, "a k'h"}, {0x0E31, 0x0E06, "a kh"},
    {0x0E31, 0x0E07, "a ng"}, {0x0E31, 0x0E08, "a c"}, {0x0E31, 0x0E09, "a ch"}, {0x0E31, 0x0E0A, "a ch"},
    {0x0E31, 0x0E0B, "a s"}, {0x0E31, 0x0E0C, "a ch"}, {0x0E31, 0x0E0D, "a y"}, {0x0E31, 0x0E0E, "a d"},
    {0x0E31, 0x0E0F, "a t"}, {0x0E31, 0x0E10, "a th"}, {0x0E31, 0x0E11, "a th"}, {0x0E31, 0x0E12, "a t'h"},
    {0x0E31, 0x0E13, "a n"}, {0x0E31, 0x0E14, "a d"}, {0x0E31, 0x0E15, "a t"}, {0x0E31, 0x0E16, "a th"},
    {0x0E31, 0x0E17, "a th"}, {0x0E31, 0x0E18, "a th"}, {0x0E31, 0x0E19, "a n"}, {0x0E31, 0x0E1A, "a b"},
    {0x0E31, 0x0E1B, "a p"}, {0x0E31, 0x0E1C, "a ph"}, {0x0E31, 0x0E1D, "a f"}, {0x0E31, 0x0E1E, "a ph"},
    {0x0E31, 0x0E1F, "a f"}, {0x0E31, 0x0E20, "a ph"}, {0x0E31, 0x0E21, "a m"}, {0x0E31, 0x0E22, "a y"},
    {0x0E31, 0x0E23, "a r"}, {0x0E31, 0x0E24, "a v"}, {0x0E31, 0x0E25, "a l"}, {0x0E31, 0x0E26, "a l"},
    {0x0E31, 0x0E27, "a w"}, {0x0E31, 0x0E28, "a s"}, {0x0E31, 0x0E29, "a s'"}, {0x0E31, 0x0E2A, "a s"},
    {0x0E31, 0x0E2B, "a h"}, {0x0E31, 0x0E2C, "a l"}, {0x0E31, 0x0E2D, "a x"}, {0x0E31, 0x0E2E, "a h"},
    {0x0E31, 0x0E30, "a a"}, {0x0E31, 0x0E32, "a a"}, {0x0E31, 0x0E33, "a a"}, {0x0E31, 0x0E40, "a e"},
    {0x0E31, 0x0E41, "a ae"}, {0x0E31, 0x0E42, "a o"}, {0x0E31, 0x0E43, "a i"}, {0x0E31, 0x0E44, "a i"},
    {0x0E31, 0x0E45, "a i"}, {0x0E31, 0x0E46, "a <<"}, {0x0E32, 0x0E05, "ak'h"}, {0x0E32, 0x0E12, "at'h"},
    {0x0E32, 0x0E29, "as'"}, {0x0E33, 0x0E05, "ak'h"}, {0x0E33, 0x0E12, "at'h"}, {0x0E33, 0x0E29, "as'"},
    {0x0E34, 0x0E01, "i k"}, {0x0E34, 0x0E02, "i kh"}, {0x0E34, 0x0E03, "i kh"}, {0x0E34, 0x0E04, "i kh"},
    {0x0E34, 0x0E05, "i k'h"}, {0x0E34, 0x0E06, "i kh"}, {0x0E34, 0x0E07, "i ng"}, {0x0E34, 0x0E08, "i c"},
    {0x0E34, 0x0E09, "i ch"}, {0x0E34, 0x0E0A, "i ch"}, {0x0E34, 0x0E0B, "i s"}, {0x0E34, 0x0E0C, "i ch"},
    {0x0E34, 0x0E0D, "i y"}, {0x0E34, 0x0E0E, "i d"}, {0x0E34, 0x0E0F, "i t"}, {0x0E34, 0x0E10, "i th"},
    {0x0E34, 0x0E11, "i th"}, {0x0E34, 0x0E12, "i t'h"}, {0x0E34, 0x0E13, "i n"}, {0x0E34, 0x0E14, "i d"},
    {0x0E34, 0x0E15, "i t"}, {0x0E34, 0x0E16, "i th"}, {0x0E34, 0x0E17, "i th"}, {0x0E34, 0x0E18, "i th"},
    {0x0E34, 0x0E19, "i n"}, {0x0E34, 0x0E1A, "i b"}, {0x0E34, 0x0E1B, "i p"}, {0x0E34, 0x0E1C, "i ph"},
    {0x0E34, 0x0E1D, "i f"}, {0x0E34, 0x0E1E, "i ph"}, {0x0E34, 0x0E1F, "i f"}, {0x0E34, 0x0E20, "i ph"},
    {0x0E34, 0x0E21, "i m"}, {0x0E34, 0x0E22, "i y"}, {0x0E34, 0x0E23, "i r"}, {0x0E34, 0x0E24, "i v"},
    {0x0E34, 0x0E25, "i l"}, {0x0E34, 0x0E26, "i l"}, {0x0E34, 0x0E27, "i w"}, {0x0E34, 0x0E28, "i s"},
    {0x0E34, 0x0E29, "i s'"}, {0x0E34, 0x0E2A, "i s"}, {0x0E34, 0x0E2B, "i h"}, {0x0E34, 0x0E2C, "i l"},
    {0x0E34, 0x0E2D, "i x"}, {0x0E34, 0x0E2E, "i h"}, {0x0E34, 0x0E30, "i a"}, {0x0E34, 0x0E32, "i a"},
    {0x0E34, 0x0E33, "i a"}, {0x0E34, 0x0E40, "i e"}, {0x0E34, 0x0E41, "i ae"}, {0x0E34, 0x0E42, "i o"},
    {0x0E34, 0x0E43, "i i"}, {0x0E34, 0x0E44, "i i"}, {0x0E34, 0x0E45, "i i"}, {0x0E34, 0x0E46, "i <<"},
    {0x0E35, 0x0E01, "i k"}, {0x0E35, 0x0E02, "i kh"}, {0x0E35, 0x0E03, "i kh"}, {0x0E35, 0x0E04, "i kh"},
    {0x0E35, 0x0E05, "i k'h"}, {0x0E35, 0x0E06, "i kh"}, {0x0E35, 0x0E07, "i ng"}, {0x0E35, 0x0E08, "i c"},
    {0x0E35, 0x0E09, "i ch"}, {0x0E35, 0x0E0A, "i ch"}, {0x0E35, 0x0E0B, "i s"}, {0x0E35, 0x0E0C, "i ch"},
    {0x0E35, 0x0E0D, "i y"}, {0x0E35, 0x0E0E, "i d"}, {0x0E35, 0x0E0F, "i t"}, {0x0E35, 0x0E10, "i th"},
    {0x0E35, 0x0E11, "i th"}, {0x0E35, 0x0E12, "i t'h"}, {0x0E35, 0x0E13, "i n"}, {0x0E35, 0x0E14, "i d"},
    {0x0E35, 0x0E15, "i t"}, {0x0E35, 0x0E16, "i th"}, {0x0E35, 0x0E17, "i th"}, {0x0E35, 0x0E18, "i th"},
    {0x0E35, 0x0E19, "i n"}, {0x0E35, 0x0E1A, "i b"}, {0x0E35, 0x0E1B, "i p"}, {0x0E35, 0x0E1C, "i ph"},
    {0x0E35, 0x0E1D, "i f"}, {0x0E35, 0x0E1E, "i ph"}, {0x0E35, 0x0E1F, "i f"}, {0x0E35, 0x0E20, "i ph"},
    {0x0E35, 0x0E21, "i m"}, {0x0E35, 0x0E22, "i y"}, {0x0E35, 0x0E23, "i r"}, {0x0E35, 0x0E24, "i v"},
    {0x0E35, 0x0E25, "i l"}, {0x0E35, 0x0E26, "i l"}, {0x0E35, 0x0E27, "i w"}, {0x0E35, 0x0E28, "i s"},
    {0x0E35, 0x0E29, "i s'"}, {0x0E35, 0x0E2A, "i s"}, {0x0E35, 0x0E2B, "i h"}, {0x0E35, 0x0E2C, "i l"},
    {0x0E35, 0x0E2D, "i x"}, {0x0E35, 0x0E2E, "i h"}, {0x0E35, 0x0E30, "i a"}, {0x0E35, 0x0E32, "i a"},
    {0x0E35, 0x0E33, "i a"}, {0x0E35, 0x0E40, "i e"}, {0x0E35, 0x0E41, "i ae"}, {0x0E35, 0x0E42, "i o"},
    {0x0E35, 0x0E43, "i i"}, {0x0E35, 0x0E44, "i i"}, {0x0E35, 0x0E45, "i i"}, {0x0E35, 0x0E46, "i <<"},
    {0x0E36, 0x0E01, "u k"}, {0x0E36, 0x0E02, "u kh"}, {0x0E36, 0x0E03, "u kh"}, {0x0E36, 0x0E04, "u kh"},
    {0x0E36, 0x0E05, "u k'h"}, {0x0E36, 0x0E06, "u kh"}, {0x0E36, 0x0E07, "u ng"}, {0x0E36, 0x0E08, "u c"},
    {0x0E36, 0x0E09, "u ch"}, {0x0E36, 0x0E0A, "u ch"}, {0x0E36, 0x0E0B, "u s"}, {0x0E36, 0x0E0C, "u ch"},
    {0x0E36, 0x0E0D, "u y"}, {0x0E36, 0x0E0E, "u d"}, {0x0E36, 0x0E0F, "u t"}, {0x0E36, 0x0E10, "u th"},
    {0x0E36, 0x0E11, "u th"}, {0x0E36, 0x0E12, "u t'h"}, {0x0E36, 0x0E13, "u n"}, {0x0E36, 0x0E14, "u d"},
    {0x0E36, 0x0E15, "u t"}, {0x0E36, 0x0E16, "u th"}, {0x0E36, 0x0E17, "u th"}, {0x0E36, 0x0E18, "u th"},
    {0x0E36, 0x0E19, "u n"}, {0x0E36, 0x0E1A, "u b"}, {0x0E36, 0x0E1B, "u p"}, {0x0E36, 0x0E1C, "u ph"},
    {0x0E36, 0x0E1D, "u f"}, {0x0E36, 0x0E1E, "u ph"}, {0x0E36, 0x0E1F, "u f"}, {0x0E36, 0x0E20, "u ph"},
    {0x0E36, 0x0E21, "u m"}, {0x0E36, 0x0E22, "u y"}, {0x0E36, 0x0E23, "u r"}, {0x0E36, 0x0E24, "u v"},
    {0x0E36, 0x0E25, "u l"}, {0x0E36, 0x0E26, "u l"}, {0x0E36, 0x0E27, "u w"}, {0x0E36, 0x0E28, "u s"},
    {0x0E36, 0x0E29, "u s'"}, {0x0E36, 0x0E2A, "u s"}, {0x0E36, 0x0E2B, "u h"}, {0x0E36, 0x0E2C, "u l"},
    {0x0E36, 0x0E2D, "u x"}, {0x0E36, 0x0E2E, "u h"}, {0x0E36, 0x0E30, "u a"}, {0x0E36, 0x0E32, "u a"},
    {0x0E36, 0x0E33, "u a"}, {0x0E36, 0x0E40, "u e"}, {0x0E36, 0x0E41, "u ae"}, {0x0E36, 0x0E42, "u o"},
    {0x0E36, 0x0E43, "u i"}, {0x0E36, 0x0E44, "u i"}, {0x0E36, 0x0E45, "u i"}, {0x0E36, 0x0E46, "u <<"},
    {0x0E37, 0x0E01, "u k"}, {0x0E37, 0x0E02, "u kh"}, {0x0E37, 0x0E03, "u kh"}, {0x0E37, 0x0E04, "u kh"},
    {0x0E37, 0x0E05, "u k'h"}, {0x0E37, 0x0E06, "u kh"}, {0x0E37, 0x0E07, "u ng"}, {0x0E37, 0x0E08, "u c"},
    {0x0E37, 0x0E09, "u ch"}, {0x0E37, 0x0E0A, "u ch"}, {0x0E37, 0x0E0B, "u s"}, {0x0E37, 0x0E0C, "u ch"},
    {0x0E37, 0x0E0D, "u y"}, {0x0E37, 0x0E0E, "u d"}, {0x0E37, 0x0E0F, "u t"}, {0x0E37, 0x0E10, "u th"},
    {0x0E37, 0x0E11, "u th"}, {0x0E37, 0x0E12, "u t'h"}, {0x0E37, 0x0E13, "u n"}, {0x0E37, 0x0E14, "u d"},
    {0x0E37, 0x0E15, "u t"}, {0x0E37, 0x0E16, "u th"}, {0x0E37, 0x0E17, "u th"}, {0x0E37, 0x0E18, "u th"},
    {0x0E37, 0x0E19, "u n"}, {0x0E37, 0x0E1A, "u b"}, {0x0E37, 0x0E1B, "u p"}, {0x0E37, 0x0E1C, "u ph"},
    {0x0E37, 0x0E1D, "u f"}, {0x0E37, 0x0E1E, "u ph"}, {0x0E37, 0x0E1F, "u f"}, {0x0E37, 0x0E20, "u ph"},
    {0x0E37, 0x0E21, "u m"}, {0x0E37, 0x0E22, "u y"}, {0x0E37, 0x0E23, "u r"}, {0x0E37, 0x0E24, "u v"},
    {0x0E37, 0x0E25, "u l"}, {0x0E37, 0x0E26, "u l"}, {0x0E37, 0x0E27, "u w"}, {0x0E37, 0x0E28, "u s"},
    {0x0E37, 0x0E29, "u s'"}, {0x0E37, 0x0E2A, "u s"}, {0x0E37, 0x0E2B, "u h"}, {0x0E37, 0x0E2C, "u l"},
    {0x0E37, 0x0E2D, "u x"}, {0x0E37, 0x0E2E, "u h"}, {0x0E37, 0x0E30, "u a"}, {0x0E37, 0x0E32, "u a"},
    {0x0E37, 0x0E33, "u a"}, {0x0E37, 0x0E40, "u e"}, {0x0E37, 0x0E41, "u ae"}, {0x0E37, 0x0E42, "u o"},
    {0x0E37, 0x0E43, "u i"}, {0x0E37, 0x0E44, "u i"}, {0x0E37, 0x0E45, "u i"}, {0x0E37, 0x0E46, "u <<"},
    {0x0E38, 0x0E01, "u k"}, {0x0E38, 0x0E02, "u kh"}, {0x0E38, 0x0E03, "u kh"}, {0x0E38, 0x0E04, "u kh"},
    {0x0E38, 0x0E05, "u k'h"}, {0x0E38, 0x0E06, "u kh"}, {0x0E38, 0x0E07, "u ng"}, {0x0E38, 0x0E08, "u c"},
    {0x0E38, 0x0E09, "u ch"}, {0x0E38, 0x0E0A, "u ch"}, {0x0E38, 0x0E0B, "u s"}, {0x0E38, 0x0E0C, "u ch"},
    {0x0E38, 0x0E0D, "u y"}, {0x0E38, 0x0E0E, "u d"}, {0x0E38, 0x0E0F, "u t"}, {0x0E38, 0x0E10, "u th"},
    {0x0E38, 0x0E11, "u th"}, {0x0E38, 0x0E12, "u t'h"}, {0x0E38, 0x0E13, "u n"}, {0x0E38, 0x0E14, "u d"},
    {0x0E38, 0x0E15, "u t"}, {0x0E38, 0x0E16, "u th"}, {0x0E38, 0x0E17, "u th"}, {0x0E38, 0x0E18, "u th"},
    {0x0E38, 0x0E19, "u n"}, {0x0E38, 0x0E1A, "u b"}, {0x0E38, 0x0E1B, "u p"}, {0x0E38, 0x0E1C, "u ph"},
    {0x0E38, 0x0E1D, "u f"}, {0x0E38, 0x0E1E, "u ph"}, {0x0E38, 0x0E1F, "u f"}, {0x0E38, 0x0E20, "u ph"},
    {0x0E38, 0x0E21, "u m"}, {0x0E38, 0x0E22, "u y"}, {0x0E38, 0x0E23, "u r"}, {0x0E38, 0x0E24, "u v"},
    {0x0E38, 0x0E25, "u l"}, {0x0E38, 0x0E26, "u l"}, {0x0E38, 0x0E27, "u w"}, {0x0E38, 0x0E28, "u s"},
    {0x0E38, 0x0E29, "u s'"}, {0x0E38, 0x0E2A, "u s"}, {0x0E38, 0x0E2B, "u h"}, {0x0E38, 0x0E2C, "u l"},
    {0x0E38, 0x0E2D, "u x"}, {0x0E38, 0x0E2E, "u h"}, {0x0E38, 0x0E30, "u a"}, {0x0E38, 0x0E32, "u a"},
    {0x0E38, 0x0E33, "u a"}, {0x0E38, 0x0E40, "u e"}, {0x0E38, 0x0E41, "u ae"}, {0x0E38, 0x0E42, "u o"},
    {0x0E38, 0x0E43, "u i"}, {0x0E38, 0x0E44, "u i"}, {0x0E38, 0x0E45, "u i"}, {0x0E38, 0x0E46, "u <<"},
    {0x0E39, 0x0E01, "u k"}, {0x0E39, 0x0E02, "u kh"}, {0x0E39, 0x0E03, "u kh"}, {0x0E39, 0x0E04, "u kh"},
    {0x0E39, 0x0E05, "u k'h"}, {0x0E39, 0x0E06, "u kh"}, {0x0E39, 0x0E07, "u ng"}, {0x0E39, 0x0E08, "u c"},
    {0x0E39, 0x0E09, "u ch"}, {0x0E39, 0x0E0A, "u ch"}, {0x0E39, 0x0E0B, "u s"}, {0x0E39, 0x0E0C, "u ch"},
    {0x0E39, 0x0E0D, "u y"}, {0x0E39, 0x0E0E, "u d"}, {0x0E39, 0x0E0F, "u t"}, {0x0E39, 0x0E10, "u th"},
    {0x0E39, 0x0E11, "u th"}, {0x0E39, 0x0E12, "u t'h"}, {0x0E39, 0x0E13, "u n"}, {0x0E39, 0x0E14, "u d"},
    {0x0E39, 0x0E15, "u t"}, {0x0E39, 0x0E16, "u th"}, {0x0E39, 0x0E17, "u th"}, {0x0E39, 0x0E18, "u th"},
    {0x0E39, 0x0E19, "u n"}, {0x0E39, 0x0E1A, "u b"}, {0x0E39, 0x0E1B, "u p"}, {0x0E39, 0x0E1C, "u ph"},
    {0x0E39, 0x0E1D, "u f"}, {0x0E39, 0x0E1E, "u ph"}, {0x0E39, 0x0E1F, "u f"}, {0x0E39, 0x0E20, "u ph"},
    {0x0E39, 0x0E21, "u m"}, {0x0E39, 0x0E22, "u y"}, {0x0E39, 0x0E23, "u r"}, {0x0E39, 0x0E24, "u v"},
    {0x0E39, 0x0E25, "u l"}, {0x0E39, 0x0E26, "u l"}, {0x0E39, 0x0E27, "u w"}, {0x0E39, 0x0E28, "u s"},
    {0x0E39, 0x0E29, "u s'"}, {0x0E39, 0x0E2A, "u s"}, {0x0E39, 0x0E2B, "u h"}, {0x0E39, 0x0E2C, "u l"},
    {0x0E39, 0x0E2D, "u x"}, {0x0E39, 0x0E2E, "u h"}, {0x0E39, 0x0E30, "u a"}, {0x0E39, 0x0E32, "u a"},
    {0x0E39, 0x0E33, "u a"}, {0x0E39, 0x0E40, "u e"}, {0x0E39, 0x0E41, "u ae"}, {0x0E39, 0x0E42, "u o"},
    {0x0E39, 0x0E43, "u i"}, {0x0E39, 0x0E44, "u i"}, {0x0E39, 0x0E45, "u i"}, {0x0E39, 0x0E46, "u <<"},
    {0x0E40, 0x0E01, "ke"}, {0x0E40, 0x0E02, "khe"}, {0x0E40, 0x0E03, "khe"}, {0x0E40, 0x0E04, "khe"},
    {0x0E40, 0x0E05, "k'he"}, {0x0E40, 0x0E06, "khe"}, {0x0E40, 0x0E07, "nge"}, {0x0E40, 0x0E08, "ce"},
    {0x0E40, 0x0E09, "che"}, {0x0E40, 0x0E0A, "che"}, {0x0E40, 0x0E0B, "se"}, {0x0E40, 0x0E0C, "che"},
    {0x0E40, 0x0E0D, "ye"}, {0x0E40, 0x0E0E, "de"}, {0x0E40, 0x0E0F, "te"}, {0x0E40, 0x0E10, "the"},
    {0x0E40, 0x0E11, "the"}, {0x0E40, 0x0E12, "t'he"}, {0x0E40, 0x0E13, "ne"}, {0x0E40, 0x0E14, "de"},
    {0x0E40, 0x0E15, "te"}, {0x0E40, 0x0E16, "the"}, {0x0E40, 0x0E17, "the"}, {0x0E40, 0x0E18, "the"},
    {0x0E40, 0x0E19, "ne"}, {0x0E40, 0x0E1A, "be"}, {0x0E40, 0x0E1B, "pe"}, {0x0E40, 0x0E1C, "phe"},
    {0x0E40, 0x0E1D, "fe"}, {0x0E40, 0x0E1E, "phe"}, {0x0E40, 0x0E1F, "fe"}, {0x0E40, 0x0E20, "phe"},
    {0x0E40, 0x0E21, "me"}, {0x0E40, 0x0E22, "ye"}, {0x0E40, 0x0E23, "re"}, {0x0E40, 0x0E24, "ve"},
    {0x0E40, 0x0E25, "le"}, {0x0E40, 0x0E26, "le"}, {0x0E40, 0x0E27, "we"}, {0x0E40, 0x0E28, "se"},
    {0x0E40, 0x0E29, "s'e"}, {0x0E40, 0x0E2A, "se"}, {0x0E40, 0x0E2B, "he"}, {0x0E40, 0x0E2C, "le"},
    {0x0E40, 0x0E2D, "xe"}, {0x0E40, 0x0E2E, "he"}, {0x0E40, 0x0E30, "ae"}, {0x0E40, 0x0E31, "ae"},
    {0x0E40, 0x0E32, "ae"}, {0x0E40, 0x0E33, "ae"}, {0x0E40, 0x0E34, "ie"}, {0x0E40, 0x0E35, "ie"},
    {0x0E40, 0x0E36, "ue"}, {0x0E40, 0x0E37, "ue"}, {0x0E40, 0x0E38, "ue"}, {0x0E40, 0x0E39, "ue"},
    {0x0E40, 0x0E45, "ie"}, {0x0E40, 0x0E46, "<<e"}, {0x0E40, 0x0E4E, "~e"}, {0x0E40, 0x0E50, "0e"},
    {0x0E40, 0x0E51, "1e"}, {0x0E40, 0x0E52, "2e"}, {0x0E40, 0x0E53, "3e"}, {0x0E40, 0x0E54, "4e"},
    {0x0E40, 0x0E55, "5e"}, {0x0E40, 0x0E56, "6e"}, {0x0E40, 0x0E57, "7e"}, {0x0E40, 0x0E58, "8e"},
    {0x0E40, 0x0E59, "9e"}, {0x0E40, 0x0E5A, "||e"}, {0x0E41, 0x0E01, "kae"}, {0x0E41, 0x0E02, "khae"},
    {0x0E41, 0x0E03, "khae"}, {0x0E41, 0x0E04, "khae"}, {0x0E41, 0x0E05, "k'hae"}, {0x0E41, 0x0E06, "khae"},
    {0x0E41, 0x0E07, "ngae"}, {0x0E41, 0x0E08, "cae"}, {0x0E41, 0x0E09, "chae"}, {0x0E41, 0x0E0A, "chae"},
    {0x0E41, 0x0E0B, "sae"}, {0x0E41, 0x0E0C, "chae"}, {0x0E41, 0x0E0D, "yae"}, {0x0E41, 0x0E0E, "dae"},
    {0x0E41, 0x0E0F, "tae"}, {0x0E41, 0x0E10, "thae"}, {0x0E41, 0x0E11, "thae"}, {0x0E41, 0x0E12, "t'hae"},
    {0x0E41, 0x0E13, "nae"}, {0x0E41, 0x0E14, "dae"}, {0x0E41, 0x0E15, "tae"}, {0x0E41, 0x0E16, "thae"},
    {0x0E41, 0x0E17, "thae"}, {0x0E41, 0x0E18, "thae"}, {0x0E41, 0x0E19, "nae"}, {0x0E41, 0x0E1A, "bae"},
    {0x0E41, 0x0E1B, "pae"}, {0x0E41, 0x0E1C, "phae"}, {0x0E41, 0x0E1D, "fae"}, {0x0E41, 0x0E1E, "phae"},
    {0x0E41, 0x0E1F, "fae"}, {0x0E41, 0x0E20, "phae"}, {0x0E41, 0x0E21, "mae"}, {0x0E41, 0x0E22, "yae"},
    {0x0E41, 0x0E23, "rae"}, {0x0E41, 0x0E24, "vae"}, {0x0E41, 0x0E25, "lae"}, {0x0E41, 0x0E26, "lae"},
    {0x0E41, 0x0E27, "wae"}, {0x0E41, 0x0E28, "sae"}, {0x0E41, 0x0E29, "s'ae"}, {0x0E41, 0x0E2A, "sae"},
    {0x0E41, 0x0E2B, "hae"}, {0x0E41, 0x0E2C, "lae"}, {0x0E41, 0x0E2D, "xae"}, {0x0E41, 0x0E2E, "hae"},
    {0x0E41, 0x0E30, "aae"}, {0x0E41, 0x0E31, "aae"}, {0x0E41, 0x0E32, "aae"}, {0x0E41, 0x0E33, "aae"},
    {0x0E41, 0x0E34, "iae"}, {0x0E41, 0x0E35, "iae"}, {0x0E41, 0x0E36, "uae"}, {0x0E41, 0x0E37, "uae"},
    {0x0E41, 0x0E38, "uae"}, {0x0E41, 0x0E39, "uae"}, {0x0E41, 0x0E45, "iae"}, {0x0E41, 0x0E46, "<<ae"},
    {0x0E41, 0x0E4E, "~ae"}, {0x0E41, 0x0E50, "0ae"}, {0x0E41, 0x0E51, "1ae"}, {0x0E41, 0x0E52, "2ae"},
    {0x0E41, 0x0E53, "3ae"}, {0x0E41, 0x0E54, "4ae"}, {0x0E41, 0x0E55, "5ae"}, {0x0E41, 0x0E56, "6ae"},
    {0x0E41, 0x0E57, "7ae"}, {0x0E41, 0x0E58, "8ae"}, {0x0E41, 0x0E59, "9ae"}, {0x0E41, 0x0E5A, "||ae"},
    {0x0E42, 0x0E01, "ko"}, {0x0E42, 0x0E02, "kho"}, {0x0E42, 0x0E03, "kho"}, {0x0E42, 0x0E04, "kho"},
    {0x0E42, 0x0E05, "k'ho"}, {0x0E42, 0x0E06, "kho"}, {0x0E42, 0x0E07, "ngo"}, {0x0E42, 0x0E08, "co"},
    {0x0E42, 0x0E09, "cho"}, {0x0E42, 0x0E0A, "cho"}, {0x0E42, 0x0E0B, "so"}, {0x0E42, 0x0E0C, "cho"},
    {0x0E42, 0x0E0D, "yo"}, {0x0E42, 0x0E0E, "do"}, {0x0E42, 0x0E0F, "to"}, {0x0E42, 0x0E10, "tho"},
    {0x0E42, 0x0E11, "tho"}, {0x0E42, 0x0E12, "t'ho"}, {0x0E42, 0x0E13, "no"}, {0x0E42, 0x0E14, "do"},
    {0x0E42, 0x0E15, "to"}, {0x0E42, 0x0E16, "tho"}, {0x0E42, 0x0E17, "tho"}, {0x0E42, 0x0E18, "tho"},
    {0x0E42, 0x0E19, "no"}, {0x0E42, 0x0E1A, "bo"}, {0x0E42, 0x0E1B, "po"}, {0x0E42, 0x0E1C, "pho"},
    {0x0E42, 0x0E1D, "fo"}, {0x0E42, 0x0E1E, "pho"}, {0x0E42, 0x0E1F, "fo"}, {0x0E42, 0x0E20, "pho"},
    {0x0E42, 0x0E21, "mo"}, {0x0E42, 0x0E22, "yo"}, {0x0E42, 0x0E23, "ro"}, {0x0E42, 0x0E24, "vo"},
    {0x0E42, 0x0E25, "lo"}, {0x0E42, 0x0E26, "lo"}, {0x0E42, 0x0E27, "wo"}, {0x0E42, 0x0E28, "so"},
    {0x0E42, 0x0E29, "s'o"}, {0x0E42, 0x0E2A, "so"}, {0x0E42, 0x0E2B, "ho"}, {0x0E42, 0x0E2C, "lo"},
    {0x0E42, 0x0E2D, "xo"}, {0x0E42, 0x0E2E, "ho"}, {0x0E42, 0x0E30, "ao"}, {0x0E42, 0x0E31, "ao"},
    {0x0E42, 0x0E32, "ao"}, {0x0E42, 0x0E33, "ao"}, {0x0E42, 0x0E34, "io"}, {0x0E42, 0x0E35, "io"},
    {0x0E42, 0x0E36, "uo"}, {0x0E42, 0x0E37, "uo"}, {0x0E42, 0x0E38, "uo"}, {0x0E42, 0x0E39, "uo"},
    {0x0E42, 0x0E45, "io"}, {0x0E42, 0x0E46, "<<o"}, {0x0E42, 0x0E4E, "~o"}, {0x0E42, 0x0E50, "0o"},
    {0x0E42, 0x0E51, "1o"}, {0x0E42, 0x0E52, "2o"}, {0x0E42, 0x0E53, "3o"}, {0x0E42, 0x0E54, "4o"},
    {0x0E42, 0x0E55, "5o"}, {0x0E42, 0x0E56, "6o"}, {0x0E42, 0x0E57, "7o"}, {0x0E42, 0x0E58, "8o"},
    {0x0E42, 0x0E59, "9o"}, {0x0E42, 0x0E5A, "||o"}, {0x0E43, 0x0E01, "ki"}, {0x0E43, 0x0E02, "khi"},
    {0x0E43, 0x0E03, "khi"}, {0x0E43, 0x0E04, "khi"}, {0x0E43, 0x0E05, "k'hi"}, {0x0E43, 0x0E06, "khi"},
    {0x0E43, 0x0E07, "ngi"}, {0x0E43, 0x0E08, "ci"}, {0x0E43, 0x0E09, "chi"}, {0x0E43, 0x0E0A, "chi"},
    {0x0E43, 0x0E0B, "si"}, {0x0E43, 0x0E0C, "chi"}, {0x0E43, 0x0E0D, "yi"}, {0x0E43, 0x0E0E, "di"},
    {0x0E43, 0x0E0F, "ti"}, {0x0E43, 0x0E10, "thi"}, {0x0E43, 0x0E11, "thi"}, {0x0E43, 0x0E12, "t'hi"},
    {0x0E43, 0x0E13, "ni"}, {0x0E43, 0x0E14, "di"}, {0x0E43, 0x0E15, "ti"}, {0x0E43, 0x0E16, "thi"},
    {0x0E43, 0x0E17, "thi"}, {0x0E43, 0x0E18, "thi"}, {0x0E43, 0x0E19, "ni"}, {0x0E43, 0x0E1A, "bi"},
    {0x0E43, 0x0E1B, "pi"}, {0x0E43, 0x0E1C, "phi"}, {0x0E43, 0x0E1D, "fi"}, {0x0E43, 0x0E1E, "phi"},
    {0x0E43, 0x0E1F, "fi"}, {0x0E43, 0x0E20, "phi"}, {0x0E43, 0x0E21, "mi"}, {0x0E43, 0x0E22, "yi"},
    {0x0E43, 0x0E23, "ri"}, {0x0E43, 0x0E24, "vi"}, {0x0E43, 0x0E25, "li"}, {0x0E43, 0x0E26, "li"},
    {0x0E43, 0x0E27, "wi"}, {0x0E43, 0x0E28, "si"}, {0x0E43, 0x0E29, "s'i"}, {0x0E43, 0x0E2A, "si"},
    {0x0E43, 0x0E2B, "hi"}, {0x0E43, 0x0E2C, "li"}, {0x0E43, 0x0E2D, "xi"}, {0x0E43, 0x0E2E, "hi"},
    {0x0E43, 0x0E30, "ai"}, {0x0E43, 0x0E31, "ai"}, {0x0E43, 0x0E32, "ai"}, {0x0E43, 0x0E33, "ai"},
    {0x0E43, 0x0E36, "ui"}, {0x0E43, 0x0E37, "ui"}, {0x0E43, 0x0E38, "ui"}, {0x0E43, 0x0E39, "ui"},
    {0x0E43, 0x0E46, "<<i"}, {0x0E43, 0x0E4E, "~i"}, {0x0E43, 0x0E50, "0i"}, {0x0E43, 0x0E51, "1i"},
    {0x0E43, 0x0E52, "2i"}, {0x0E43, 0x0E53, "3i"}, {0x0E43, 0x0E54, "4i"}, {0x0E43, 0x0E55, "5i"},
    {0x0E43, 0x0E56, "6i"}, {0x0E43, 0x0E57, "7i"}, {0x0E43, 0x0E58, "8i"}, {0x0E43, 0x0E59, "9i"},
    {0x0E43, 0x0E5A, "||i"}, {0x0E44, 0x0E01, "ki"}, {0x0E44, 0x0E02, "khi"}, {0x0E44, 0x0E03, "khi"},
    {0x0E44, 0x0E04, "khi"}, {0x0E44, 0x0E05, "k'hi"}, {0x0E44, 0x0E06, "khi"}, {0x0E44, 0x0E07, "ngi"},
    {0x0E44, 0x0E08, "ci"}, {0x0E44, 0x0E09, "chi"}, {0x0E44, 0x0E0A, "chi"}, {0x0E44, 0x0E0B, "si"},
    {0x0E44, 0x0E0C, "chi"}, {0x0E44, 0x0E0D, "yi"}, {0x0E44, 0x0E0E, "di"}, {0x0E44, 0x0E0F, "ti"},
    {0x0E44, 0x0E10, "thi"}, {0x0E44, 0x0E11, "thi"}, {0x0E44, 0x0E12, "t'hi"}, {0x0E44, 0x0E13, "ni"},
    {0x0E44, 0x0E14, "di"}, {0x0E44, 0x0E15, "ti"}, {0x0E44, 0x0E16, "thi"}, {0x0E44, 0x0E17, "thi"},
    {0x0E44, 0x0E18, "thi"}, {0x0E44, 0x0E19, "ni"}, {0x0E44, 0x0E1A, "bi"}, {0x0E44, 0x0E1B, "pi"},
    {0x0E44, 0x0E1C, "phi"}, {0x0E44, 0x0E1D, "fi"}, {0x0E44, 0x0E1E, "phi"}, {0x0E44, 0x0E1F, "fi"},
    {0x0E44, 0x0E20, "phi"}, {0x0E44, 0x0E21, "mi"}, {0x0E44, 0x0E22, "yi"}, {0x0E44, 0x0E23, "ri"},
    {0x0E44, 0x0E24, "vi"}, {0x0E44, 0x0E25, "li"}, {0x0E44, 0x0E26, "li"}, {0x0E44, 0x0E27, "wi"},
    {0x0E44, 0x0E28, "si"}, {0x0E44, 0x0E29, "s'i"}, {0x0E44, 0x0E2A, "si"}, {0x0E44, 0x0E2B, "hi"},
    {0x0E44, 0x0E2C, "li"}, {0x0E44, 0x0E2D, "xi"}, {0x0E44, 0x0E2E, "hi"}, {0x0E44, 0x0E30, "ai"},
    {0x0E44, 0x0E31, "ai"}, {0x0E44, 0x0E32, "ai"}, {0x0E44, 0x0E33, "ai"}, {0x0E44, 0x0E36, "ui"},
    {0x0E44, 0x0E37, "ui"}, {0x0E44, 0x0E38, "ui"}, {0x0E44, 0x0E39, "ui"}, {0x0E44, 0x0E46, "<<i"},
    {0x0E44, 0x0E4E, "~i"}, {0x0E44, 0x0E50, "0i"}, {0x0E44, 0x0E51, "1i"}, {0x0E44, 0x0E52, "2i"},
    {0x0E44, 0x0E53, "3i"}, {0x0E44, 0x0E54, "4i"}, {0x0E44, 0x0E55, "5i"}, {0x0E44, 0x0E56, "6i"},
    {0x0E44, 0x0E57, "7i"}, {0x0E44, 0x0E58, "8i"}, {0x0E44, 0x0E59, "9i"}, {0x0E44, 0x0E5A, "||i"},
    {0x0E45, 0x0E05, "ik'h"}, {0x0E45, 0x0E12, "it'h"}, {0x0E45, 0x0E29, "is'"}, {0x0E46, 0x0E05, "<<k'h"},
    {0x0E46, 0x0E12, "<<t'h"}, {0x0E46, 0x0E29, "<<s'"}, {0x0E4E, 0x0E01, "~ k"}, {0x0E4E, 0x0E02, "~ kh"},
    {0x0E4E, 0x0E03, "~ kh"}, {0x0E4E, 0x0E04, "~ kh"}, {0x0E4E, 0x0E05, "~ k'h"}, {0x0E4E, 0x0E06, "~ kh"},
    {0x0E4E, 0x0E07, "~ ng"}, {0x0E4E, 0x0E08, "~ c"}, {0x0E4E, 0x0E09, "~ ch"}, {0x0E4E, 0x0E0A, "~ ch"},
    {0x0E4E, 0x0E0B, "~ s"}, {0x0E4E, 0x0E0C, "~ ch"}, {0x0E4E, 0x0E0D, "~ y"}, {0x0E4E, 0x0E0E, "~ d"},
    {0x0E4E, 0x0E0F, "~ t"}, {0x0E4E, 0x0E10, "~ th"}, {0x0E4E, 0x0E11, "~ th"}, {0x0E4E, 0x0E12, "~ t'h"},
    {0x0E4E, 0x0E13, "~ n"}, {0x0E4E, 0x0E14, "~ d"}, {0x0E4E, 0x0E15, "~ t"}, {0x0E4E, 0x0E16, "~ th"},
    {0x0E4E, 0x0E17, "~ th"}, {0x0E4E, 0x0E18, "~ th"}, {0x0E4E, 0x0E19, "~ n"}, {0x0E4E, 0x0E1A, "~ b"},
    {0x0E4E, 0x0E1B, "~ p"}, {0x0E4E, 0x0E1C, "~ ph"}, {0x0E4E, 0x0E1D, "~ f"}, {0x0E4E, 0x0E1E, "~ ph"},
    {0x0E4E, 0x0E1F, "~ f"}, {0x0E4E, 0x0E20, "~ ph"}, {0x0E4E, 0x0E21, "~ m"}, {0x0E4E, 0x0E22, "~ y"},
    {0x0E4E, 0x0E23, "~ r"}, {0x0E4E, 0x0E24, "~ v"}, {0x0E4E, 0x0E25, "~ l"}, {0x0E4E, 0x0E26, "~ l"},
    {0x0E4E, 0x0E27, "~ w"}, {0x0E4E, 0x0E28, "~ s"}, {0x0E4E, 0x0E29, "~ s'"}, {0x0E4E, 0x0E2A, "~ s"},
    {0x0E4E, 0x0E2B, "~ h"}, {0x0E4E, 0x0E2C, "~ l"}, {0x0E4E, 0x0E2D, "~ x"}, {0x0E4E, 0x0E2E, "~ h"},
    {0x0E4E, 0x0E30, "~ a"}, {0x0E4E, 0x0E32, "~ a"}, {0x0E4E, 0x0E33, "~ a"}, {0x0E4E, 0x0E40, "~ e"},
    {0x0E4E, 0x0E41, "~ ae"}, {0x0E4E, 0x0E42, "~ o"}, {0x0E4E, 0x0E43, "~ i"}, {0x0E4E, 0x0E44, "~ i"},
    {0x0E4E, 0x0E45, "~ i"}, {0x0E4E, 0x0E46, "~ <<"}, {0x0E50, 0x0E05, "0k'h"}, {0x0E50, 0x0E12, "0t'h"},
    {0x0E50, 0x0E29, "0s'"}, {0x0E51, 0x0E05, "1k'h"}, {0x0E51, 0x0E12, "1t'h"}, {0x0E51, 0x0E29, "1s'"},
    {0x0E52, 0x0E05, "2k'h"}, {0x0E52, 0x0E12, "2t'h"}, {0x0E52, 0x0E29, "2s'"}, {0x0E53, 0x0E05, "3k'h"},
    {0x0E53, 0x0E12, "3t'h"}, {0x0E53, 0x0E29, "3s'"}, {0x0E54, 0x0E05, "4k'h"}, {0x0E54, 0x0E12, "4t'h"},
    {0x0E54, 0x0E29, "4s'"}, {0x0E55, 0x0E05, "5k'h"}, {0x0E55, 0x0E12, "5t'h"}, {0x0E55, 0x0E29, "5s'"},
    {0x0E56, 0x0E05, "6k'h"}, {0x0E56, 0x0E12, "6t'h"}, {0x0E56, 0x0E29, "6s'"}, {0x0E57, 0x0E05, "7k'h"},
    {0x0E57, 0x0E12, "7t'h"}, {0x0E57, 0x0E29, "7s'"}, {0x0E58, 0x0E05, "8k'h"}, {0x0E58, 0x0E12, "8t'h"},
    {0x0E58, 0x0E29, "8s'"}, {0x0E59, 0x0E05, "9k'h"}, {0x0E59, 0x0E12, "9t'h"}, {0x0E59, 0x0E29, "9s'"},
    {0x0E5A, 0x0E05, "||k'h"}, {0x0E5A, 0x0E12, "||t'h"}, {0x0E5A, 0x0E29, "||s'"}, {0x3041, 0x309D, "~aa"},
    {0x3041, 0x309E, "~aa"}, {0x3041, 0x30FD, "~aa"}, {0x3041, 0x30FE, "~aa"}, {0x3042, 0x309D, "aa"},
    {0x3042, 0x309E, "aa"}, {0x3042, 0x30FD, "aa"}, {0x3042, 0x30FE, "aa"}, {0x3043, 0x309D, "~ii"},
    {0x3043, 0x309E, "~ii"}, {0x3043, 0x30FD, "~ii"}, {0x3043, 0x30FE, "~ii"}, {0x3044, 0x309D, "ii"},
    {0x3044, 0x309E, "ii"}, {0x3044, 0x30FD, "ii"}, {0x3044, 0x30FE, "ii"}, {0x3045, 0x309D, "~uu"},
    {0x3045, 0x309E, "~uu"}, {0x3045, 0x30FD, "~uu"}, {0x3045, 0x30FE, "~uu"}, {0x3046, 0x3099, "vu"},
    {0x3046, 0x309D, "uu"}, {0x3046, 0x309E, "uu"}, {0x3046, 0x30FD, "uu"}, {0x3046, 0x30FE, "uu"},
    {0x3047, 0x309D, "~ee"}, {0x3047, 0x309E, "~ee"}, {0x3047, 0x30FD, "~ee"}, {0x3047, 0x30FE, "~ee"},
    {0x3048, 0x309D, "ee"}, {0x3048, 0x309E, "ee"}, {0x3048, 0x30FD, "ee"}, {0x3048, 0x30FE, "ee"},
    {0x3049, 0x309D, "~oo"}, {0x3049, 0x309E, "~oo"}, {0x3049, 0x30FD, "~oo"}, {0x3049, 0x30FE, "~oo"},
    {0x304A, 0x309D, "oo"}, {0x304A, 0x309E, "oo"}, {0x304A, 0x30FD, "oo"}, {0x304A, 0x30FE, "oo"},
    {0x304B, 0x3099, "ga"}, {0x304B, 0x309D, "kaka"}, {0x304B, 0x309E, "kaga"}, {0x304B, 0x30FD, "kaka"},
    {0x304B, 0x30FE, "kaga"}, {0x304C, 0x309D, "gaga"}, {0x304C, 0x309E, "gaga"}, {0x304C, 0x30FD, "gaga"},
    {0x304C, 0x30FE, "gaga"}, {0x304D, 0x3043, "kyi"}, {0x304D, 0x3047, "kye"}, {0x304D, 0x3083, "kya"},
    {0x304D, 0x3085, "kyu"}, {0x304D, 0x3087, "kyo"}, {0x304D, 0x3099, "gi"}, {0x304D, 0x309D, "kiki"},
    {0x304D, 0x309E, "kigi"}, {0x304D, 0x30A3, "kyi"}, {0x304D, 0x30A7, "kye"}, {0x304D, 0x30E3, "kya"},
    {0x304D, 0x30E5, "kyu"}, {0x304D, 0x30E7, "kyo"}, {0x304D, 0x30FD, "kiki"}, {0x304D, 0x30FE, "kigi"},
    {0x304E, 0x3043, "gyi"}, {0x304E, 0x3047, "gye"}, {0x304E, 0x3083, "gya"}, {0x304E, 0x3085, "gyu"},
    {0x304E, 0x3087, "gyo"}, {0x304E, 0x309D, "gigi"}, {0x304E, 0x309E, "gigi"}, {0x304E, 0x30A3, "gyi"},
    {0x304E, 0x30A7, "gye"}, {0x304E, 0x30E3, "gya"}, {0x304E, 0x30E5, "gyu"}, {0x304E, 0x30E7, "gyo"},
    {0x304E, 0x30FD, "gigi"}, {0x304E, 0x30FE, "gigi"}, {0x304F, 0x3099, "gu"}, {0x304F, 0x309D, "kuku"},
    {0x304F, 0x309E, "kugu"}, {0x304F, 0x30FD, "kuku"}, {0x304F, 0x30FE, "kugu"}, {0x3050, 0x309D, "gugu"},
    {0x3050, 0x309E, "gugu"}, {0x3050, 0x30FD, "gugu"}, {0x3050, 0x30FE, "gugu"}, {0x3051, 0x3099, "ge"},
    {0x3051, 0x309D, "keke"}, {0x3051, 0x309E, "kege"}, {0x3051, 0x30FD, "keke"}, {0x3051, 0x30FE, "kege"},
    {0x3052, 0x309D, "gege"}, {0x3052, 0x309E, "gege"}, {0x3052, 0x30FD, "gege"}, {0x3052, 0x30FE, "gege"},
    {0x3053, 0x3099, "go"}, {0x3053, 0x309D, "koko"}, {0x3053, 0x309E, "kogo"}, {0x3053, 0x30FD, "koko"},
    {0x3053, 0x30FE, "kogo"}, {0x3054, 0x309D, "gogo"}, {0x3054, 0x309E, "gogo"}, {0x3054, 0x30FD, "gogo"},
    {0x3054, 0x30FE, "gogo"}, {0x3055, 0x3099, "za"}, {0x3055, 0x309D, "sasa"}, {0x3055, 0x309E, "saza"},
    {0x3055, 0x30FD, "sasa"}, {0x3055, 0x30FE, "saza"}, {0x3056, 0x309D, "zaza"}, {0x3056, 0x309E, "zaza"},
    {0x3056, 0x30FD, "zaza"}, {0x3056, 0x30FE, "zaza"}, {0x3057, 0x3047, "she"}, {0x3057, 0x3083, "sha"},
    {0x3057, 0x3085, "shu"}, {0x3057, 0x3087, "sho"}, {0x3057, 0x3099, "ji"}, {0x3057, 0x309D, "shihi"},
    {0x3057, 0x309E, "shiji"}, {0x3057, 0x30FD, "shihi"}, {0x3057, 0x30FE, "shiji"}, {0x3058, 0x3047, "je"},
    {0x3058, 0x3083, "ja"}, {0x3058, 0x3085, "ju"}, {0x3058, 0x3087, "jo"}, {0x3058, 0x309D, "jiji"},
    {0x3058, 0x309E, "jiji"}, {0x3058, 0x30FD, "jiji"}, {0x3058, 0x30FE, "jiji"}, {0x3059, 0x3099, "zu"},
    {0x3059, 0x309D, "susu"}, {0x3059, 0x309E, "suzu"}, {0x3059, 0x30FD, "susu"}, {0x3059, 0x30FE, "suzu"},
    {0x305A, 0x309D, "zuzu"}, {0x305A, 0x309E, "zuzu"}, {0x305A, 0x30FD, "zuzu"}, {0x305A, 0x30FE, "zuzu"},
    {0x305B, 0x3043, "si"}, {0x305B, 0x3099, "ze"}, {0x305B, 0x309D, "sese"}, {0x305B, 0x309E, "seze"},
    {0x305B, 0x30FD, "sese"}, {0x305B, 0x30FE, "seze"}, {0x305C, 0x3043, "zi"}, {0x305C, 0x309D, "zeze"},
    {0x305C, 0x309E, "zeze"}, {0x305C, 0x30FD, "zeze"}, {0x305C, 0x30FE, "zeze"}, {0x305D, 0x3099, "zo"},
    {0x305D, 0x309D, "soso"}, {0x305D, 0x309E, "sozo"}, {0x305D, 0x30FD, "soso"}, {0x305D, 0x30FE, "sozo"},
    {0x305E, 0x309D, "zozo"}, {0x305E, 0x309E, "zozo"}, {0x305E, 0x30FD, "zozo"}, {0x305E, 0x30FE, "zozo"},
    {0x305F, 0x3099, "da"}, {0x305F, 0x309D, "tata"}, {0x305F, 0x309E, "tada"}, {0x305F, 0x30FD, "tata"},
    {0x305F, 0x30FE, "tada"}, {0x3060, 0x309D, "dada"}, {0x3060, 0x309E, "dada"}, {0x3060, 0x30FD, "dada"},
    {0x3060, 0x30FE, "dada"}, {0x3061, 0x3047, "che"}, {0x3061, 0x3083, "cha"}, {0x3061, 0x3085, "chu"},
    {0x3061, 0x3087, "cho"}, {0x3061, 0x3099, "dji"}, {0x3061, 0x309D, "chihi"}, {0x3061, 0x309E, "chidji"},
    {0x3061, 0x30FD, "chihi"}, {0x3061, 0x30FE, "chidji"}, {0x3062, 0x3047, "dje"}, {0x3062, 0x3083, "dja"},
    {0x3062, 0x3085, "dju"}, {0x3062, 0x3087, "djo"}, {0x3062, 0x309D, "djiji"}, {0x3062, 0x309E, "djiji"},
    {0x3062, 0x30FD, "djiji"}, {0x3062, 0x30FE, "djiji"}, {0x3063, 0x304B, "kka"}, {0x3063, 0x304C, "gga"},
    {0x3063, 0x304D, "kki"}, {0x3063, 0x304E, "ggi"}, {0x3063, 0x304F, "kku"}, {0x3063, 0x3050, "ggu"},
    {0x3063, 0x3051, "kke"}, {0x3063, 0x3052, "gge"}, {0x3063, 0x3053, "kko"}, {0x3063, 0x3054, "ggo"},
    {0x3063, 0x3055, "ssa"}, {0x3063, 0x3056, "zza"}, {0x3063, 0x3057, "sshi"}, {0x3063, 0x3058, "jji"},
    {0x3063, 0x3059, "ssu"}, {0x3063, 0x305A, "zzu"}, {0x3063, 0x305B, "sse"}, {0x3063, 0x305C, "zze"},
    {0x3063, 0x305D, "sso"}, {0x3063, 0x305E, "zzo"}, {0x3063, 0x305F, "tta"}, {0x3063, 0x3060, "dda"},
    {0x3063, 0x3061, "tchi"}, {0x3063, 0x3062, "ddji"}, {0x3063, 0x3064, "ttsu"}, {0x3063, 0x3065, "ddzu"},
    {0x3063, 0x3066, "tte"}, {0x3063, 0x3067, "dde"}, {0x3063, 0x3068, "tto"}, {0x3063, 0x3069, "ddo"},
    {0x3063, 0x306A, "nna"}, {0x3063, 0x306B, "nni"}, {0x3063, 0x306C, "nnu"}, {0x3063, 0x306D, "nne"},
    {0x3063, 0x306E, "nno"}, {0x3063, 0x306F, "hha"}, {0x3063, 0x3070, "bba"}, {0x3063, 0x3071, "ppa"},
    {0x3063, 0x3072, "hhi"}, {0x3063, 0x3073, "bbi"}, {0x3063, 0x3074, "ppi"}, {0x3063, 0x3075, "ffu"},
    {0x3063, 0x3076, "bbu"}, {0x3063, 0x3077, "ppu"}, {0x3063, 0x3078, "hhe"}, {0x3063, 0x3079, "bbe"},
    {0x3063, 0x307A, "ppe"}, {0x3063, 0x307B, "hho"}, {0x3063, 0x307C, "bbo"}, {0x3063, 0x307D, "ppo"},
    {0x3063, 0x307E, "mma"}, {0x3063, 0x307F, "mmi"}, {0x3063, 0x3080, "mmu"}, {0x3063, 0x3081, "mme"},
    {0x3063, 0x3082, "mmo"}, {0x3063, 0x3084, "yya"}, {0x3063, 0x3086, "yyu"}, {0x3063, 0x3088, "yyo"},
    {0x3063, 0x3089, "rra"}, {0x3063, 0x308A, "rri"}, {0x3063, 0x308B, "rru"}, {0x3063, 0x308C, "rre"},
    {0x3063, 0x308D, "rro"}, {0x3063, 0x308F, "wwa"}, {0x3063, 0x3090, "wwi"}, {0x3063, 0x3091, "wwe"},
    {0x3063, 0x3092, "wwo"}, {0x3063, 0x3093, "nn"}, {0x3063, 0x309D, "~tsusu"}, {0x3063, 0x309E, "~tsudzu"},
    {0x3063, 0x30AB, "kka"}, {0x3063, 0x30AD, "kki"}, {0x3063, 0x30AF, "kku"}, {0x3063, 0x30B1, "kke"},
    {0x3063, 0x30B3, "kko"}, {0x3063, 0x30B5, "ssa"}, {0x3063, 0x30B7, "sshi"}, {0x3063, 0x30B9, "ssu"},
    {0x3063, 0x30BB, "sse"}, {0x3063, 0x30BD, "sso"}, {0x3063, 0x30BF, "tta"}, {0x3063, 0x30C1, "tchi"},
    {0x3063, 0x30C4, "ttsu"}, {0x3063, 0x30C6, "tte"}, {0x3063, 0x30C8, "tto"}, {0x3063, 0x30CA, "nna"},
    {0x3063, 0x30CB, "nni"}, {0x3063, 0x30CC, "nnu"}, {0x3063, 0x30CD, "nne"}, {0x3063, 0x30CE, "nno"},
    {0x3063, 0x30CF, "hha"}, {0x3063, 0x30D2, "hhi"}, {0x3063, 0x30D5, "ffu"}, {0x3063, 0x30D8, "hhe"},
    {0x3063, 0x30DB, "hho"}, {0x3063, 0x30DE, "mma"}, {0x3063, 0x30DF, "mmi"}, {0x3063, 0x30E0, "mmu"},
    {0x3063, 0x30E1, "mme"}, {0x3063, 0x30E2, "mmo"}, {0x3063, 0x30E4, "yya"}, {0x3063, 0x30E6, "yyu"},
    {0x3063, 0x30E8, "yyo"}, {0x3063, 0x30E9, "rra"}, {0x3063, 0x30EA, "rri"}, {0x3063, 0x30EB, "rru"},
    {0x3063, 0x30EC, "rre"}, {0x3063, 0x30ED, "rro"}, {0x3063, 0x30EF, "wwa"}, {0x3063, 0x30F0, "wwi"},
    {0x3063, 0x30F1, "wwe"}, {0x3063, 0x30F2, "wwo"}, {0x3063, 0x30F3, "nn"}, {0x3063, 0x30FD, "~tsusu"},
    {0x3063, 0x30FE, "~tsudzu"}, {0x3064, 0x3099, "dzu"}, {0x3064, 0x309D, "tsusu"}, {0x3064, 0x309E, "tsudzu"},
    {0x3064, 0x30FD, "tsusu"}, {0x3064, 0x30FE, "tsudzu"}, {0x3065, 0x309D, "dzuzu"},
    {0x3065, 0x309E, "dzudzu"}, {0x3065, 0x30FD, "dzuzu"}, {0x3065, 0x30FE, "dzudzu"}, {0x3066, 0x3043, "ti"},
    {0x3066, 0x3045, "tu"}, {0x3066, 0x3099, "de"}, {0x3066, 0x309D, "tete"}, {0x3066, 0x309E, "tede"},
    {0x3066, 0x30FD, "tete"}, {0x3066, 0x30FE, "tede"}, {0x3067, 0x3043, "di"}, {0x3067, 0x3045, "du"},
    {0x3067, 0x309D, "dede"}, {0x3067, 0x309E, "dede"}, {0x3067, 0x30FD, "dede"}, {0x3067, 0x30FE, "dede"},
    {0x3068, 0x3099, "do"}, {0x3068, 0x309D, "toto"}, {0x3068, 0x309E, "todo"}, {0x3068, 0x30FD, "toto"},
    {0x3068, 0x30FE, "todo"}, {0x3069, 0x309D, "dodo"}, {0x3069, 0x309E, "dodo"}, {0x3069, 0x30FD, "dodo"},
    {0x3069, 0x30FE, "dodo"}, {0x306A, 0x309D, "nana"}, {0x306A, 0x309E, "nana"}, {0x306A, 0x30FD, "nana"},
    {0x306A, 0x30FE, "nana"}, {0x306B, 0x3043, "nyi"}, {0x306B, 0x3047, "nye"}, {0x306B, 0x3083, "nya"},
    {0x306B, 0x3085, "nyu"}, {0x306B, 0x3087, "nyo"}, {0x306B, 0x309D, "nini"}, {0x306B, 0x309E, "nini"},
    {0x306B, 0x30A3, "nyi"}, {0x306B, 0x30A7, "nye"}, {0x306B, 0x30E3, "nya"}, {0x306B, 0x30E5, "nyu"},
    {0x306B, 0x30E7, "nyo"}, {0x306B, 0x30FD, "nini"}, {0x306B, 0x30FE, "nini"}, {0x306C, 0x309D, "nunu"},
    {0x306C, 0x309E, "nunu"}, {0x306C, 0x30FD, "nunu"}, {0x306C, 0x30FE, "nunu"}, {0x306D, 0x309D, "nene"},
    {0x306D, 0x309E, "nene"}, {0x306D, 0x30FD, "nene"}, {0x306D, 0x30FE, "nene"}, {0x306E, 0x309D, "nono"},
    {0x306E, 0x309E, "nono"}, {0x306E, 0x30FD, "nono"}, {0x306E, 0x30FE, "nono"}, {0x306F, 0x3099, "ba"},
    {0x306F, 0x309D, "haha"}, {0x306F, 0x309E, "haha"}, {0x306F, 0x30FD, "haha"}, {0x306F, 0x30FE, "haha"},
    {0x3070, 0x309D, "baba"}, {0x3070, 0x309E, "baha"}, {0x3070, 0x30FD, "baba"}, {0x3070, 0x30FE, "baha"},
    {0x3071, 0x309D, "papa"}, {0x3071, 0x309E, "papa"}, {0x3071, 0x30FD, "papa"}, {0x3071, 0x30FE, "papa"},
    {0x3072, 0x3043, "hyi"}, {0x3072, 0x3047, "hye"}, {0x3072, 0x3083, "hya"}, {0x3072, 0x3085, "hyu"},
    {0x3072, 0x3087, "hyo"}, {0x3072, 0x3099, "bi"}, {0x3072, 0x309D, "hihi"}, {0x3072, 0x309E, "hihi"},
    {0x3072, 0x30A3, "hyi"}, {0x3072, 0x30A7, "hye"}, {0x3072, 0x30E3, "hya"}, {0x3072, 0x30E5, "hyu"},
    {0x3072, 0x30E7, "hyo"}, {0x3072, 0x30FD, "hihi"}, {0x3072, 0x30FE, "hihi"}, {0x3073, 0x3043, "byi"},
    {0x3073, 0x3047, "bye"}, {0x3073, 0x3083, "bya"}, {0x3073, 0x3085, "byu"}, {0x3073, 0x3087, "byo"},
    {0x3073, 0x309D, "bibi"}, {0x3073, 0x309E, "bihi"}, {0x3073, 0x30A3, "byi"}, {0x3073, 0x30A7, "bye"},
    {0x3073, 0x30E3, "bya"}, {0x3073, 0x30E5, "byu"}, {0x3073, 0x30E7, "byo"}, {0x3073, 0x30FD, "bibi"},
    {0x3073, 0x30FE, "bihi"}, {0x3074, 0x3043, "pyi"}, {0x3074, 0x3047, "pye"}, {0x3074, 0x3083, "pya"},
    {0x3074, 0x3085, "pyu"}, {0x3074, 0x3087, "pyo"}, {0x3074, 0x309D, "pipi"}, {0x3074, 0x309E, "pipi"},
    {0x3074, 0x30A3, "pyi"}, {0x3074, 0x30A7, "pye"}, {0x3074, 0x30E3, "pya"}, {0x3074, 0x30E5, "pyu"},
    {0x3074, 0x30E7, "pyo"}, {0x3074, 0x30FD, "pipi"}, {0x3074, 0x30FE, "pipi"}, {0x3075, 0x3041, "fa"},
    {0x3075, 0x3043, "fi"}, {0x3075, 0x3047, "fe"}, {0x3075, 0x3049, "fo"}, {0x3075, 0x3099, "bu"},
    {0x3075, 0x309D, "fufu"}, {0x3075, 0x309E, "fufu"}, {0x3075, 0x30FD, "fufu"}, {0x3075, 0x30FE, "fufu"},
    {0x3076, 0x309D, "bubu"}, {0x3076, 0x309E, "buhu"}, {0x3076, 0x30FD, "bubu"}, {0x3076, 0x30FE, "buhu"},
    {0x3077, 0x309D, "pupu"}, {0x3077, 0x309E, "pupu"}, {0x3077, 0x30FD, "pupu"}, {0x3077, 0x30FE, "pupu"},
    {0x3078, 0x3045, "hu"}, {0x3078, 0x3099, "be"}, {0x3078, 0x309D, "hehe"}, {0x3078, 0x309E, "hehe"},
    {0x3078, 0x30FD, "hehe"}, {0x3078, 0x30FE, "hehe"}, {0x3079, 0x309D, "bebe"}, {0x3079, 0x309E, "behe"},
    {0x3079, 0x30FD, "bebe"}, {0x3079, 0x30FE, "behe"}, {0x307A, 0x309D, "pepe"}, {0x307A, 0x309E, "pepe"},
    {0x307A, 0x30FD, "pepe"}, {0x307A, 0x30FE, "pepe"}, {0x307B, 0x3099, "bo"}, {0x307B, 0x309D, "hoho"},
    {0x307B, 0x309E, "hoho"}, {0x307B, 0x30FD, "hoho"}, {0x307B, 0x30FE, "hoho"}, {0x307C, 0x309D, "bobo"},
    {0x307C, 0x309E, "boho"}, {0x307C, 0x30FD, "bobo"}, {0x307C, 0x30FE, "boho"}, {0x307D, 0x309D, "popo"},
    {0x307D, 0x309E, "popo"}, {0x307D, 0x30FD, "popo"}, {0x307D, 0x30FE, "popo"}, {0x307E, 0x309D, "mama"},
    {0x307E, 0x309E, "mama"}, {0x307E, 0x30FD, "mama"}, {0x307E, 0x30FE, "mama"}, {0x307F, 0x3043, "myi"},
    {0x307F, 0x3047, "mye"}, {0x307F, 0x3083, "mya"}, {0x307F, 0x3085, "myu"}, {0x307F, 0x3087, "myo"},
    {0x307F, 0x309D, "mimi"}, {0x307F, 0x309E, "mimi"}, {0x307F, 0x30A3, "myi"}, {0x307F, 0x30A7, "mye"},
    {0x307F, 0x30E3, "mya"}, {0x307F, 0x30E5, "myu"}, {0x307F, 0x30E7, "myo"}, {0x307F, 0x30FD, "mimi"},
    {0x307F, 0x30FE, "mimi"}, {0x3080, 0x309D, "mumu"}, {0x3080, 0x309E, "mumu"}, {0x3080, 0x30FD, "mumu"},
    {0x3080, 0x30FE, "mumu"}, {0x3081, 0x309D, "meme"}, {0x3081, 0x309E, "meme"}, {0x3081, 0x30FD, "meme"},
    {0x3081, 0x30FE, "meme"}, {0x3082, 0x309D, "momo"}, {0x3082, 0x309E, "momo"}, {0x3082, 0x30FD, "momo"},
    {0x3082, 0x30FE, "momo"}, {0x3083, 0x309D, "~yaa"}, {0x3083, 0x309E, "~yaa"}, {0x3083, 0x30FD, "~yaa"},
    {0x3083, 0x30FE, "~yaa"}, {0x3084, 0x309D, "yaa"}, {0x3084, 0x309E, "yaa"}, {0x3084, 0x30FD, "yaa"},
    {0x3084, 0x30FE, "yaa"}, {0x3085, 0x309D, "~yuu"}, {0x3085, 0x309E, "~yuu"}, {0x3085, 0x30FD, "~yuu"},
    {0x3085, 0x30FE, "~yuu"}, {0x3086, 0x309D, "yuu"}, {0x3086, 0x309E, "yuu"}, {0x3086, 0x30FD, "yuu"},
    {0x3086, 0x30FE, "yuu"}, {0x3087, 0x309D, "~yoo"}, {0x3087, 0x309E, "~yoo"}, {0x3087, 0x30FD, "~yoo"},
    {0x3087, 0x30FE, "~yoo"}, {0x3088, 0x309D, "yoo"}, {0x3088, 0x309E, "yoo"}, {0x3088, 0x30FD, "yoo"},
    {0x3088, 0x30FE, "yoo"}, {0x3089, 0x309D, "rara"}, {0x3089, 0x309E, "rara"}, {0x3089, 0x30FD, "rara"},
    {0x3089, 0x30FE, "rara"}, {0x308A, 0x3043, "ryi"}, {0x308A, 0x3047, "rye"}, {0x308A, 0x3083, "rya"},
    {0x308A, 0x3085, "ryu"}, {0x308A, 0x3087, "ryo"}, {0x308A, 0x309D, "riri"}, {0x308A, 0x309E, "riri"},
    {0x308A, 0x30A3, "ryi"}, {0x308A, 0x30A7, "rye"}, {0x308A, 0x30E3, "rya"}, {0x308A, 0x30E5, "ryu"},
    {0x308A, 0x30E7, "ryo"}, {0x308A, 0x30FD, "riri"}, {0x308A, 0x30FE, "riri"}, {0x308B, 0x309D, "ruru"},
    {0x308B, 0x309E, "ruru"}, {0x308B, 0x30FD, "ruru"}, {0x308B, 0x30FE, "ruru"}, {0x308C, 0x309D, "rere"},
    {0x308C, 0x309E, "rere"}, {0x308C, 0x30FD, "rere"}, {0x308C, 0x30FE, "rere"}, {0x308D, 0x309D, "roro"},
    {0x308D, 0x309E, "roro"}, {0x308D, 0x30FD, "roro"}, {0x308D, 0x30FE, "roro"}, {0x308E, 0x309D, "~wawa"},
    {0x308E, 0x309E, "~wava"}, {0x308E, 0x30FD, "~wawa"}, {0x308E, 0x30FE, "~wava"}, {0x308F, 0x3099, "va"},
    {0x308F, 0x309D, "wawa"}, {0x308F, 0x309E, "wava"}, {0x308F, 0x30FD, "wawa"}, {0x308F, 0x30FE, "wava"},
    {0x3090, 0x3099, "vi"}, {0x3090, 0x309D, "wiwi"}, {0x3090, 0x309E, "wivi"}, {0x3090, 0x30FD, "wiwi"},
    {0x3090, 0x30FE, "wivi"}, {0x3091, 0x3099, "ve"}, {0x3091, 0x309D, "wewe"}, {0x3091, 0x309E, "weve"},
    {0x3091, 0x30FD, "wewe"}, {0x3091, 0x30FE, "weve"}, {0x3092, 0x3099, "vo"}, {0x3092, 0x309D, "wowo"},
    {0x3092, 0x309E, "wovo"}, {0x3092, 0x30FD, "wowo"}, {0x3092, 0x30FE, "wovo"}, {0x3093, 0x309D, "nn"},
    {0x3093, 0x309E, "nn"}, {0x3093, 0x30FD, "nn"}, {0x3093, 0x30FE, "nn"}, {0x3094, 0x309D, "vuvu"},
    {0x3094, 0x309E, "vuvu"}, {0x3094, 0x30FD, "vuvu"}, {0x3094, 0x30FE, "vuvu"}, {0x30A1, 0x309D, "~aa"},
    {0x30A1, 0x309E, "~aa"}, {0x30A1, 0x30FD, "~aa"}, {0x30A1, 0x30FE, "~aa"}, {0x30A2, 0x309D, "aa"},
    {0x30A2, 0x309E, "aa"}, {0x30A2, 0x30FD, "aa"}, {0x30A2, 0x30FE, "aa"}, {0x30A3, 0x309D, "~ii"},
    {0x30A3, 0x309E, "~ii"}, {0x30A3, 0x30FD, "~ii"}, {0x30A3, 0x30FE, "~ii"}, {0x30A4, 0x309D, "ii"},
    {0x30A4, 0x309E, "ii"}, {0x30A4, 0x30FD, "ii"}, {0x30A4, 0x30FE, "ii"}, {0x30A5, 0x309D, "~uu"},
    {0x30A5, 0x309E, "~uu"}, {0x30A5, 0x30FD, "~uu"}, {0x30A5, 0x30FE, "~uu"}, {0x30A6, 0x3099, "vu"},
    {0x30A6, 0x309D, "uu"}, {0x30A6, 0x309E, "uu"}, {0x30A6, 0x30FD, "uu"}, {0x30A6, 0x30FE, "uu"},
    {0x30A7, 0x309D, "~ee"}, {0x30A7, 0x309E, "~ee"}, {0x30A7, 0x30FD, "~ee"}, {0x30A7, 0x30FE, "~ee"},
    {0x30A8, 0x309D, "ee"}, {0x30A8, 0x309E, "ee"}, {0x30A8, 0x30FD, "ee"}, {0x30A8, 0x30FE, "ee"},
    {0x30A9, 0x309D, "~oo"}, {0x30A9, 0x309E, "~oo"}, {0x30A9, 0x30FD, "~oo"}, {0x30A9, 0x30FE, "~oo"},
    {0x30AA, 0x309D, "oo"}, {0x30AA, 0x309E, "oo"}, {0x30AA, 0x30FD, "oo"}, {0x30AA, 0x30FE, "oo"},
    {0x30AB, 0x3099, "ga"}, {0x30AB, 0x309D, "kaka"}, {0x30AB, 0x309E, "kaga"}, {0x30AB, 0x30FD, "kaka"},
    {0x30AB, 0x30FE, "kaga"}, {0x30AC, 0x309D, "gaga"}, {0x30AC, 0x309E, "gaga"}, {0x30AC, 0x30FD, "gaga"},
    {0x30AC, 0x30FE, "gaga"}, {0x30AD, 0x3099, "gi"}, {0x30AD, 0x309D, "kiki"}, {0x30AD, 0x309E, "kigi"},
    {0x30AD, 0x30A3, "kyi"}, {0x30AD, 0x30A7, "kye"}, {0x30AD, 0x30E3, "kya"}, {0x30AD, 0x30E5, "kyu"},
    {0x30AD, 0x30E7, "kyo"}, {0x30AD, 0x30FD, "kiki"}, {0x30AD, 0x30FE, "kigi"}, {0x30AE, 0x309D, "gigi"},
    {0x30AE, 0x309E, "gigi"}, {0x30AE, 0x30A3, "gyi"}, {0x30AE, 0x30A7, "gye"}, {0x30AE, 0x30E3, "gya"},
    {0x30AE, 0x30E5, "gyu"}, {0x30AE, 0x30E7, "gyo"}, {0x30AE, 0x30FD, "gigi"}, {0x30AE, 0x30FE, "gigi"},
    {0x30AF, 0x3099, "gu"}, {0x30AF, 0x309D, "kuku"}, {0x30AF, 0x309E, "kugu"}, {0x30AF, 0x30FD, "kuku"},
    {0x30AF, 0x30FE, "kugu"}, {0x30B0, 0x309D, "gugu"}, {0x30B0, 0x309E, "gugu"}, {0x30B0, 0x30FD, "gugu"},
    {0x30B0, 0x30FE, "gugu"}, {0x30B1, 0x3099, "ge"}, {0x30B1, 0x309D, "keke"}, {0x30B1, 0x309E, "kege"},
    {0x30B1, 0x30FD, "keke"}, {0x30B1, 0x30FE, "kege"}, {0x30B2, 0x309D, "gege"}, {0x30B2, 0x309E, "gege"},
    {0x30B2, 0x30FD, "gege"}, {0x30B2, 0x30FE, "gege"}, {0x30B3, 0x3099, "go"}, {0x30B3, 0x309D, "koko"},
    {0x30B3, 0x309E, "kogo"}, {0x30B3, 0x30FD, "koko"}, {0x30B3, 0x30FE, "kogo"}, {0x30B4, 0x309D, "gogo"},
    {0x30B4, 0x309E, "gogo"}, {0x30B4, 0x30FD, "gogo"}, {0x30B4, 0x30FE, "gogo"}, {0x30B5, 0x3099, "za"},
    {0x30B5, 0x309D, "sasa"}, {0x30B5, 0x309E, "saza"}, {0x30B5, 0x30FD, "sasa"}, {0x30B5, 0x30FE, "saza"},
    {0x30B6, 0x309D, "zaza"}, {0x30B6, 0x309E, "zaza"}, {0x30B6, 0x30FD, "zaza"}, {0x30B6, 0x30FE, "zaza"},
    {0x30B7, 0x3099, "ji"}, {0x30B7, 0x309D, "shihi"}, {0x30B7, 0x309E, "shiji"}, {0x30B7, 0x30A7, "she"},
    {0x30B7, 0x30E3, "sha"}, {0x30B7, 0x30E5, "shu"}, {0x30B7, 0x30E7, "sho"}, {0x30B7, 0x30FD, "shihi"},
    {0x30B7, 0x30FE, "shiji"}, {0x30B8, 0x309D, "jiji"}, {0x30B8, 0x309E, "jiji"}, {0x30B8, 0x30A7, "je"},
    {0x30B8, 0x30E3, "ja"}, {0x30B8, 0x30E5, "ju"}, {0x30B8, 0x30E7, "jo"}, {0x30B8, 0x30FD, "jiji"},
    {0x30B8, 0x30FE, "jiji"}, {0x30B9, 0x3099, "zu"}, {0x30B9, 0x309D, "susu"}, {0x30B9, 0x309E, "suzu"},
    {0x30B9, 0x30FD, "susu"}, {0x30B9, 0x30FE, "suzu"}, {0x30BA, 0x309D, "zuzu"}, {0x30BA, 0x309E, "zuzu"},
    {0x30BA, 0x30FD, "zuzu"}, {0x30BA, 0x30FE, "zuzu"}, {0x30BB, 0x3099, "ze"}, {0x30BB, 0x309D, "sese"},
    {0x30BB, 0x309E, "seze"}, {0x30BB, 0x30A3, "si"}, {0x30BB, 0x30FD, "sese"}, {0x30BB, 0x30FE, "seze"},
    {0x30BC, 0x309D, "zeze"}, {0x30BC, 0x309E, "zeze"}, {0x30BC, 0x30A3, "zi"}, {0x30BC, 0x30FD, "zeze"},
    {0x30BC, 0x30FE, "zeze"}, {0x30BD, 0x3099, "zo"}, {0x30BD, 0x309D, "soso"}, {0x30BD, 0x309E, "sozo"},
    {0x30BD, 0x30FD, "soso"}, {0x30BD, 0x30FE, "sozo"}, {0x30BE, 0x309D, "zozo"}, {0x30BE, 0x309E, "zozo"},
    {0x30BE, 0x30FD, "zozo"}, {0x30BE, 0x30FE, "zozo"}, {0x30BF, 0x3099, "da"}, {0x30BF, 0x309D, "tata"},
    {0x30BF, 0x309E, "tada"}, {0x30BF, 0x30FD, "tata"}, {0x30BF, 0x30FE, "tada"}, {0x30C0, 0x309D, "dada"},
    {0x30C0, 0x309E, "dada"}, {0x30C0, 0x30FD, "dada"}, {0x30C0, 0x30FE, "dada"}, {0x30C1, 0x3099, "dji"},
    {0x30C1, 0x309D, "chihi"}, {0x30C1, 0x309E, "chidji"}, {0x30C1, 0x30A7, "che"}, {0x30C1, 0x30E3, "cha"},
    {0x30C1, 0x30E5, "chu"}, {0x30C1, 0x30E7, "cho"}, {0x30C1, 0x30FD, "chihi"}, {0x30C1, 0x30FE, "chidji"},
    {0x30C2, 0x309D, "djiji"}, {0x30C2, 0x309E, "djiji"}, {0x30C2, 0x30A7, "dje"}, {0x30C2, 0x30E3, "dja"},
    {0x30C2, 0x30E5, "dju"}, {0x30C2, 0x30E7, "djo"}, {0x30C2, 0x30FD, "djiji"}, {0x30C2, 0x30FE, "djiji"},
    {0x30C3, 0x304B, "kka"}, {0x30C3, 0x304D, "kki"}, {0x30C3, 0x304F, "kku"}, {0x30C3, 0x3051, "kke"},
    {0x30C3, 0x3053, "kko"}, {0x30C3, 0x3055, "ssa"}, {0x30C3, 0x3057, "sshi"}, {0x30C3, 0x3059, "ssu"},
    {0x30C3, 0x305B, "sse"}, {0x30C3, 0x305D, "sso"}, {0x30C3, 0x305F, "tta"}, {0x30C3, 0x3061, "tchi"},
    {0x30C3, 0x3064, "ttsu"}, {0x30C3, 0x3066, "tte"}, {0x30C3, 0x3068, "tto"}, {0x30C3, 0x306A, "nna"},
    {0x30C3, 0x306B, "nni"}, {0x30C3, 0x306C, "nnu"}, {0x30C3, 0x306D, "nne"}, {0x30C3, 0x306E, "nno"},
    {0x30C3, 0x306F, "hha"}, {0x30C3, 0x3072, "hhi"}, {0x30C3, 0x3075, "ffu"}, {0x30C3, 0x3078, "hhe"},
    {0x30C3, 0x307B, "hho"}, {0x30C3, 0x307E, "mma"}, {0x30C3, 0x307F, "mmi"}, {0x30C3, 0x3080, "mmu"},
    {0x30C3, 0x3081, "mme"}, {0x30C3, 0x3082, "mmo"}, {0x30C3, 0x3084, "yya"}, {0x30C3, 0x3086, "yyu"},
    {0x30C3, 0x3088, "yyo"}, {0x30C3, 0x3089, "rra"}, {0x30C3, 0x308A, "rri"}, {0x30C3, 0x308B, "rru"},
    {0x30C3, 0x308C, "rre"}, {0x30C3, 0x308D, "rro"}, {0x30C3, 0x308F, "wwa"}, {0x30C3, 0x3090, "wwi"},
    {0x30C3, 0x3091, "wwe"}, {0x30C3, 0x3092, "wwo"}, {0x30C3, 0x309D, "~tsusu"}, {0x30C3, 0x309E, "~tsudzu"},
    {0x30C3, 0x30AB, "kka"}, {0x30C3, 0x30AC, "gga"}, {0x30C3, 0x30AD, "kki"}, {0x30C3, 0x30AE, "ggi"},
    {0x30C3, 0x30AF, "kku"}, {0x30C3, 0x30B0, "ggu"}, {0x30C3, 0x30B1, "kke"}, {0x30C3, 0x30B2, "gge"},
    {0x30C3, 0x30B3, "kko"}, {0x30C3, 0x30B4, "ggo"}, {0x30C3, 0x30B5, "ssa"}, {0x30C3, 0x30B6, "zza"},
    {0x30C3, 0x30B7, "sshi"}, {0x30C3, 0x30B8, "jji"}, {0x30C3, 0x30B9, "ssu"}, {0x30C3, 0x30BA, "zzu"},
    {0x30C3, 0x30BB, "sse"}, {0x30C3, 0x30BC, "zze"}, {0x30C3, 0x30BD, "sso"}, {0x30C3, 0x30BE, "zzo"},
    {0x30C3, 0x30BF, "tta"}, {0x30C3, 0x30C0, "dda"}, {0x30C3, 0x30C1, "tchi"}, {0x30C3, 0x30C2, "ddji"},
    {0x30C3, 0x30C4, "ttsu"}, {0x30C3, 0x30C5, "ddzu"}, {0x30C3, 0x30C6, "tte"}, {0x30C3, 0x30C7, "dde"},
    {0x30C3, 0x30C8, "tto"}, {0x30C3, 0x30C9, "ddo"}, {0x30C3, 0x30CA, "nna"}, {0x30C3, 0x30CB, "nni"},
    {0x30C3, 0x30CC, "nnu"}, {0x30C3, 0x30CD, "nne"}, {0x30C3, 0x30CE, "nno"}, {0x30C3, 0x30CF, "hha"},
    {0x30C3, 0x30D0, "bba"}, {0x30C3, 0x30D1, "ppa"}, {0x30C3, 0x30D2, "hhi"}, {0x30C3, 0x30D3, "bbi"},
    {0x30C3, 0x30D4, "ppi"}, {0x30C3, 0x30D5, "ffu"}, {0x30C3, 0x30D6, "bbu"}, {0x30C3, 0x30D7, "ppu"},
    {0x30C3, 0x30D8, "hhe"}, {0x30C3, 0x30D9, "bbe"}, {0x30C3, 0x30DA, "ppe"}, {0x30C3, 0x30DB, "hho"},
    {0x30C3, 0x30DC, "bbo"}, {0x30C3, 0x30DD, "ppo"}, {0x30C3, 0x30DE, "mma"}, {0x30C3, 0x30DF, "mmi"},
    {0x30C3, 0x30E0, "mmu"}, {0x30C3, 0x30E1, "mme"}, {0x30C3, 0x30E2, "mmo"}, {0x30C3, 0x30E4, "yya"},
    {0x30C3, 0x30E6, "yyu"}, {0x30C3, 0x30E8, "yyo"}, {0x30C3, 0x30E9, "rra"}, {0x30C3, 0x30EA, "rri"},
    {0x30C3, 0x30EB, "rru"}, {0x30C3, 0x30EC, "rre"}, {0x30C3, 0x30ED, "rro"}, {0x30C3, 0x30EF, "wwa"},
    {0x30C3, 0x30F0, "wwi"}, {0x30C3, 0x30F1, "wwe"}, {0x30C3, 0x30F2, "wwo"}, {0x30C3, 0x30F3, "nn"},
    {0x30C3, 0x30F7, "vva"}, {0x30C3, 0x30F8, "vvi"}, {0x30C3, 0x30F9, "vve"}, {0x30C3, 0x30FA, "vvo"},
    {0x30C3, 0x30FD, "~tsusu"}, {0x30C3, 0x30FE, "~tsudzu"}, {0x30C4, 0x3099, "dzu"}, {0x30C4, 0x309D, "tsusu"},
    {0x30C4, 0x309E, "tsudzu"}, {0x30C4, 0x30FD, "tsusu"}, {0x30C4, 0x30FE, "tsudzu"},
    {0x30C5, 0x309D, "dzuzu"}, {0x30C5, 0x309E, "dzudzu"}, {0x30C5, 0x30FD, "dzuzu"},
    {0x30C5, 0x30FE, "dzudzu"}, {0x30C6, 0x3099, "de"}, {0x30C6, 0x309D, "tete"}, {0x30C6, 0x309E, "tede"},
    {0x30C6, 0x30A3, "ti"}, {0x30C6, 0x30A5, "tu"}, {0x30C6, 0x30FD, "tete"}, {0x30C6, 0x30FE, "tede"},
    {0x30C7, 0x309D, "dede"}, {0x30C7, 0x309E, "dede"}, {0x30C7, 0x30A3, "di"}, {0x30C7, 0x30A5, "du"},
    {0x30C7, 0x30FD, "dede"}, {0x30C7, 0x30FE, "dede"}, {0x30C8, 0x3099, "do"}, {0x30C8, 0x309D, "toto"},
    {0x30C8, 0x309E, "todo"}, {0x30C8, 0x30FD, "toto"}, {0x30C8, 0x30FE, "todo"}, {0x30C9, 0x309D, "dodo"},
    {0x30C9, 0x309E, "dodo"}, {0x30C9, 0x30FD, "dodo"}, {0x30C9, 0x30FE, "dodo"}, {0x30CA, 0x309D, "nana"},
    {0x30CA, 0x309E, "nana"}, {0x30CA, 0x30FD, "nana"}, {0x30CA, 0x30FE, "nana"}, {0x30CB, 0x309D, "nini"},
    {0x30CB, 0x309E, "nini"}, {0x30CB, 0x30A3, "nyi"}, {0x30CB, 0x30A7, "nye"}, {0x30CB, 0x30E3, "nya"},
    {0x30CB, 0x30E5, "nyu"}, {0x30CB, 0x30E7, "nyo"}, {0x30CB, 0x30FD, "nini"}, {0x30CB, 0x30FE, "nini"},
    {0x30CC, 0x309D, "nunu"}, {0x30CC, 0x309E, "nunu"}, {0x30CC, 0x30FD, "nunu"}, {0x30CC, 0x30FE, "nunu"},
    {0x30CD, 0x309D, "nene"}, {0x30CD, 0x309E, "nene"}, {0x30CD, 0x30FD, "nene"}, {0x30CD, 0x30FE, "nene"},
    {0x30CE, 0x309D, "nono"}, {0x30CE, 0x309E, "nono"}, {0x30CE, 0x30FD, "nono"}, {0x30CE, 0x30FE, "nono"},
    {0x30CF, 0x3099, "ba"}, {0x30CF, 0x309A, "pa"}, {0x30CF, 0x309D, "haha"}, {0x30CF, 0x309E, "haha"},
    {0x30CF, 0x30FD, "haha"}, {0x30CF, 0x30FE, "haha"}, {0x30D0, 0x309D, "baba"}, {0x30D0, 0x309E, "baha"},
    {0x30D0, 0x30FD, "baba"}, {0x30D0, 0x30FE, "baha"}, {0x30D1, 0x309D, "papa"}, {0x30D1, 0x309E, "papa"},
    {0x30D1, 0x30FD, "papa"}, {0x30D1, 0x30FE, "papa"}, {0x30D2, 0x3099, "bi"}, {0x30D2, 0x309A, "pi"},
    {0x30D2, 0x309D, "hihi"}, {0x30D2, 0x309E, "hihi"}, {0x30D2, 0x30A3, "hyi"}, {0x30D2, 0x30A7, "hye"},
    {0x30D2, 0x30E3, "hya"}, {0x30D2, 0x30E5, "hyu"}, {0x30D2, 0x30E7, "hyo"}, {0x30D2, 0x30FD, "hihi"},
    {0x30D2, 0x30FE, "hihi"}, {0x30D3, 0x309D, "bibi"}, {0x30D3, 0x309E, "bihi"}, {0x30D3, 0x30A3, "byi"},
    {0x30D3, 0x30A7, "bye"}, {0x30D3, 0x30E3, "bya"}, {0x30D3, 0x30E5, "byu"}, {0x30D3, 0x30E7, "byo"},
    {0x30D3, 0x30FD, "bibi"}, {0x30D3, 0x30FE, "bihi"}, {0x30D4, 0x309D, "pipi"}, {0x30D4, 0x309E, "pipi"},
    {0x30D4, 0x30A3, "pyi"}, {0x30D4, 0x30A7, "pye"}, {0x30D4, 0x30E3, "pya"}, {0x30D4, 0x30E5, "pyu"},
    {0x30D4, 0x30E7, "pyo"}, {0x30D4, 0x30FD, "pipi"}, {0x30D4, 0x30FE, "pipi"}, {0x30D5, 0x3099, "bu"},
    {0x30D5, 0x309A, "pu"}, {0x30D5, 0x309D, "fufu"}, {0x30D5, 0x309E, "fufu"}, {0x30D5, 0x30A1, "fa"},
    {0x30D5, 0x30A3, "fi"}, {0x30D5, 0x30A7, "fe"}, {0x30D5, 0x30A9, "fo"}, {0x30D5, 0x30FD, "fufu"},
    {0x30D5, 0x30FE, "fufu"}, {0x30D6, 0x309D, "bubu"}, {0x30D6, 0x309E, "buhu"}, {0x30D6, 0x30FD, "bubu"},
    {0x30D6, 0x30FE, "buhu"}, {0x30D7, 0x309D, "pupu"}, {0x30D7, 0x309E, "pupu"}, {0x30D7, 0x30FD, "pupu"},
    {0x30D7, 0x30FE, "pupu"}, {0x30D8, 0x3099, "be"}, {0x30D8, 0x309A, "pe"}, {0x30D8, 0x309D, "hehe"},
    {0x30D8, 0x309E, "hehe"}, {0x30D8, 0x30A5, "hu"}, {0x30D8, 0x30FD, "hehe"}, {0x30D8, 0x30FE, "hehe"},
    {0x30D9, 0x309D, "bebe"}, {0x30D9, 0x309E, "behe"}, {0x30D9, 0x30FD, "bebe"}, {0x30D9, 0x30FE, "behe"},
    {0x30DA, 0x309D, "pepe"}, {0x30DA, 0x309E, "pepe"}, {0x30DA, 0x30FD, "pepe"}, {0x30DA, 0x30FE, "pepe"},
    {0x30DB, 0x3099, "bo"}, {0x30DB, 0x309A, "po"}, {0x30DB, 0x309D, "hoho"}, {0x30DB, 0x309E, "hoho"},
    {0x30DB, 0x30FD, "hoho"}, {0x30DB, 0x30FE, "hoho"}, {0x30DC, 0x309D, "bobo"}, {0x30DC, 0x309E, "boho"},
    {0x30DC, 0x30FD, "bobo"}, {0x30DC, 0x30FE, "boho"}, {0x30DD, 0x309D, "popo"}, {0x30DD, 0x309E, "popo"},
    {0x30DD, 0x30FD, "popo"}, {0x30DD, 0x30FE, "popo"}, {0x30DE, 0x309D, "mama"}, {0x30DE, 0x309E, "mama"},
    {0x30DE, 0x30FD, "mama"}, {0x30DE, 0x30FE, "mama"}, {0x30DF, 0x309D, "mimi"}, {0x30DF, 0x309E, "mimi"},
    {0x30DF, 0x30A3, "myi"}, {0x30DF, 0x30A7, "mye"}, {0x30DF, 0x30E3, "mya"}, {0x30DF, 0x30E5, "myu"},
    {0x30DF, 0x30E7, "myo"}, {0x30DF, 0x30FD, "mimi"}, {0x30DF, 0x30FE, "mimi"}, {0x30E0, 0x309D, "mumu"},
    {0x30E0, 0x309E, "mumu"}, {0x30E0, 0x30FD, "mumu"}, {0x30E0, 0x30FE, "mumu"}, {0x30E1, 0x309D, "meme"},
    {0x30E1, 0x309E, "meme"}, {0x30E1, 0x30FD, "meme"}, {0x30E1, 0x30FE, "meme"}, {0x30E2, 0x309D, "momo"},
    {0x30E2, 0x309E, "momo"}, {0x30E2, 0x30FD, "momo"}, {0x30E2, 0x30FE, "momo"}, {0x30E3, 0x309D, "~yaa"},
    {0x30E3, 0x309E, "~yaa"}, {0x30E3, 0x30FD, "~yaa"}, {0x30E3, 0x30FE, "~yaa"}, {0x30E4, 0x309D, "yaa"},
    {0x30E4, 0x309E, "yaa"}, {0x30E4, 0x30FD, "yaa"}, {0x30E4, 0x30FE, "yaa"}, {0x30E5, 0x309D, "~yuu"},
    {0x30E5, 0x309E, "~yuu"}, {0x30E5, 0x30FD, "~yuu"}, {0x30E5, 0x30FE, "~yuu"}, {0x30E6, 0x309D, "yuu"},
    {0x30E6, 0x309E, "yuu"}, {0x30E6, 0x30FD, "yuu"}, {0x30E6, 0x30FE, "yuu"}, {0x30E7, 0x309D, "~yoo"},
    {0x30E7, 0x309E, "~yoo"}, {0x30E7, 0x30FD, "~yoo"}, {0x30E7, 0x30FE, "~yoo"}, {0x30E8, 0x309D, "yoo"},
    {0x30E8, 0x309E, "yoo"}, {0x30E8, 0x30FD, "yoo"}, {0x30E8, 0x30FE, "yoo"}, {0x30E9, 0x309D, "rara"},
    {0x30E9, 0x309E, "rara"}, {0x30E9, 0x30FD, "rara"}, {0x30E9, 0x30FE, "rara"}, {0x30EA, 0x309D, "riri"},
    {0x30EA, 0x309E, "riri"}, {0x30EA, 0x30A3, "ryi"}, {0x30EA, 0x30A7, "rye"}, {0x30EA, 0x30E3, "rya"},
    {0x30EA, 0x30E5, "ryu"}, {0x30EA, 0x30E7, "ryo"}, {0x30EA, 0x30FD, "riri"}, {0x30EA, 0x30FE, "riri"},
    {0x30EB, 0x309D, "ruru"}, {0x30EB, 0x309E, "ruru"}, {0x30EB, 0x30FD, "ruru"}, {0x30EB, 0x30FE, "ruru"},
    {0x30EC, 0x309D, "rere"}, {0x30EC, 0x309E, "rere"}, {0x30EC, 0x30FD, "rere"}, {0x30EC, 0x30FE, "rere"},
    {0x30ED, 0x309D, "roro"}, {0x30ED, 0x309E, "roro"}, {0x30ED, 0x30FD, "roro"}, {0x30ED, 0x30FE, "roro"},
    {0x30EE, 0x309D, "~wawa"}, {0x30EE, 0x309E, "~wava"}, {0x30EE, 0x30FD, "~wawa"}, {0x30EE, 0x30FE, "~wava"},
    {0x30EF, 0x3099, "va"}, {0x30EF, 0x309D, "wawa"}, {0x30EF, 0x309E, "wava"}, {0x30EF, 0x30FD, "wawa"},
    {0x30EF, 0x30FE, "wava"}, {0x30F0, 0x3099, "vi"}, {0x30F0, 0x309D, "wiwi"}, {0x30F0, 0x309E, "wivi"},
    {0x30F0, 0x30FD, "wiwi"}, {0x30F0, 0x30FE, "wivi"}, {0x30F1, 0x3099, "ve"}, {0x30F1, 0x309D, "wewe"},
    {0x30F1, 0x309E, "weve"}, {0x30F1, 0x30FD, "wewe"}, {0x30F1, 0x30FE, "weve"}, {0x30F2, 0x3099, "vo"},
    {0x30F2, 0x309D, "wowo"}, {0x30F2, 0x309E, "wovo"}, {0x30F2, 0x30FD, "wowo"}, {0x30F2, 0x30FE, "wovo"},
    {0x30F3, 0x309D, "nn"}, {0x30F3, 0x309E, "nn"}, {0x30F3, 0x30FD, "nn"}, {0x30F3, 0x30FE, "nn"},
    {0x30F4, 0x309D, "vuvu"}, {0x30F4, 0x309E, "vuvu"}, {0x30F4, 0x30FD, "vuvu"}, {0x30F4, 0x30FE, "vuvu"},
    {0x30F5, 0x309D, "~kaka"}, {0x30F5, 0x309E, "~kaga"}, {0x30F5, 0x30FD, "~kaka"}, {0x30F5, 0x30FE, "~kaga"},
    {0x30F6, 0x309D, "~keke"}, {0x30F6, 0x309E, "~kege"}, {0x30F6, 0x30FD, "~keke"}, {0x30F6, 0x30FE, "~kege"},
    {0x30F7, 0x309D, "vava"}, {0x30F7, 0x309E, "vava"}, {0x30F7, 0x30FD, "vava"}, {0x30F7, 0x30FE, "vava"},
    {0x30F8, 0x309D, "vivi"}, {0x30F8, 0x309E, "vivi"}, {0x30F8, 0x30FD, "vivi"}, {0x30F8, 0x30FE, "vivi"},
    {0x30F9, 0x309D, "veve"}, {0x30F9, 0x309E, "veve"}, {0x30F9, 0x30FD, "veve"}, {0x30F9, 0x30FE, "veve"},
    {0x30FA, 0x309D, "vovo"}, {0x30FA, 0x309E, "vovo"}, {0x30FA, 0x30FD, "vovo"}, {0x30FA, 0x30FE, "vovo"},
};
inline constexpr const char* kKoreanLead[] = {
    "g", "kk", "n", "d", "tt", "l", "m", "b", "pp", "s", "ss", "", "j", "jj", "ch", "k", "t", "p", "h"};
inline constexpr const char* kKoreanVowel[] = {
    "a", "ae", "ya", "yae", "eo", "e", "yeo", "ye", "o", "wa", "wae", "oe", "yo", "u", "wo", "we", "wi", "yu", "eu", "ui", "i"};
inline constexpr const char* kKoreanTail[] = {
    "", "g", "kk", "gs", "n", "nj", "nh", "d", "l", "lg", "lm", "lb", "ls", "lt", "lp", "lh", "m", "b", "bs", "s", "ss", "ng", "j", "ch", "k", "t", "p", "h"};
}  // namespace pgr4
