// The dialogue of an event (Media\Event\Event\*.dat) as European discs have it.
//
// The game reads five languages: Japanese, English, French, German and Spanish. European discs (and their Sega GT
// 2002 double pack) have Italian too, a sixth in every table, so that all after the counts is a table off when read
// as five: a line's style was its neighbour's text id. The section is four words, then the number of lines of each
// language, then for each line its pages, text id, style, second box flag and wait (a table of all languages each),
// then the frames of each page, then the text, every page ended by "$r".
#include <string.h>
#include <vector>
#include "../platform.h"

namespace {

typedef unsigned int Word;

// Whether the section reads right with so many languages: as many ends of a page in the text as there are pages.
bool Fits(const unsigned char * section, size_t size, int languages, size_t * textAt) {
	const Word * words = (const Word *)section;
	size_t at = 4 + languages, lines = 0, pages = 0, ends = 0;
	if (at * 4 > size) return false;
	for (int i = 0; i < languages; i++) {
		if (words[4 + i] > 1024) return false;
		lines += words[4 + i];
	}
	if ((at + lines) * 4 > size) return false;
	for (size_t i = 0; i < lines; i++) {
		if (words[at + i] > 1024) return false;
		pages += words[at + i];
	}
	at += 5 * lines + pages;
	if (at * 4 > size) return false;
	for (size_t i = at * 4; i + 1 < size; i++) {
		if (section[i] == '$' && section[i + 1] == 'r') ends++, i++;
	}
	*textAt = at * 4;
	return ends == pages;
}

// Takes the last of six languages out, where the section is.
size_t DropSixth(unsigned char * section, size_t size, size_t textAt) {
	const Word * words = (const Word *)section;
	const Word * pageCounts = words + 10;
	size_t kept = 0, lines, keptPages = 0, pages = 0;
	for (int i = 0; i < 5; i++) kept += words[4 + i];
	lines = kept + words[9];
	for (size_t i = 0; i < lines; i++) {
		pages += pageCounts[i];
		if (i < kept) keptPages += pageCounts[i];
	}
	std::vector<Word> out(words, words + 9);
	for (int table = 0; table < 5; table++) {
		const Word * from = pageCounts + table * lines;
		out.insert(out.end(), from, from + kept);
	}
	const Word * frames = pageCounts + 5 * lines;
	out.insert(out.end(), frames, frames + keptPages);
	// The Italian text is the last, and nothing reads that far: it can stay.
	size_t made = out.size() * 4;
	memmove(section + made, section + textAt, size - textAt);
	memcpy(section, out.data(), made);
	return made;
}

// The game counts a page's frames from when its text is all written. A European section says by a bit of its fourth
// word that they count from when the page begins: the time its text takes to write is taken off.
void HoldAfterWriting(unsigned char * section, size_t size, size_t textAt) {
	Word * words = (Word *)section;
	if (!(words[3] & 4)) return;
	words[3] &= ~4u;
	Word delay = words[1];
	size_t lines = 0, line = 0, at = textAt;
	for (int i = 0; i < 5; i++) lines += words[4 + i];
	const Word * pageCounts = words + 9;
	Word * frames = words + 9 + 5 * lines;
	for (int language = 0; language < 5; language++) {
		for (Word i = 0; i < words[4 + language]; i++, line++) {
			for (Word page = 0; page < pageCounts[line]; page++, frames++) {
				Word characters = 0;
				while (at + 1 < size && !(section[at] == '$' && section[at + 1] == 'r')) {
					unsigned char c = section[at];
					if (c == '$') {
						at += 2;   // a new line or a colour
						continue;
					}
					bool wide = language == 0 && ((c >= 0x81 && c <= 0x9F) || c >= 0xE0);   // Shift JIS
					at += wide ? 2 : 1;
					characters++;
				}
				at += 2;
				Word writing = characters * delay;
				if (*frames) *frames = *frames > writing ? *frames - writing : 1;
			}
		}
	}
}

}

void PlatformEventDialogue(void * section, unsigned size) {
	unsigned char * bytes = (unsigned char *)section;
	size_t textAt;
	if (!Fits(bytes, size, 5, &textAt)) {
		if (!Fits(bytes, size, 6, &textAt)) return;
		textAt = DropSixth(bytes, size, textAt);
	}
	HoldAfterWriting(bytes, size, textAt);
}
