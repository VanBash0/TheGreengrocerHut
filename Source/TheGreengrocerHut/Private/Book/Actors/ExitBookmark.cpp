#include "Book/Actors/ExitBookmark.h"

void AExitBookmark::OnBookmarkClicked_Implementation()
{
	if (!OwningBook || OwningBook->bIsFlippingSequenceActive) { return; }
	
	OwningBook->ExitFromBook();
}
