#include "StateTrees/SlashStateTreeUtils.h"

#include "PropertyBindingPath.h"
#include "StateTreePropertyBindings.h"

#if WITH_EDITOR
FString SlashStateTree::GetBindingSourceName(const IStateTreeBindingLookup& BindingLookup, const FGuid& NodeID,
                                             const FName PropertyName)
{
	const FPropertyBindingPath TargetPath(NodeID, PropertyName);
	const FPropertyBindingPath* SourcePath = BindingLookup.GetPropertyBindingSource(TargetPath);

	if (!SourcePath)
	{
		return FString();
	}

	// A binding is stored as a list of segments, e.g. Actor then PatrolRadius. Join them with dots.
	FString SourceName;
	for (int32 SegmentIndex = 0; SegmentIndex < SourcePath->NumSegments(); ++SegmentIndex)
	{
		if (SegmentIndex > 0)
		{
			SourceName.AppendChar(TEXT('.'));
		}
		SourceName += SourcePath->GetSegment(SegmentIndex).GetName().ToString();
	}

	return SourceName;
}
#endif
