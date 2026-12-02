#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ArmyComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"

namespace ArmyTestUtils
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** A throwaway world: members are real actors. */
	struct FArmyTestWorld
	{
		UWorld* World = nullptr;

		FArmyTestWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (World && GEngine)
			{
				GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			}
		}

		~FArmyTestWorld()
		{
			if (World)
			{
				if (GEngine)
				{
					GEngine->DestroyWorldContext(World);
				}
				World->DestroyWorld(false);
			}
		}

		AActor* Spawn() const { return World ? World->SpawnActor<AActor>() : nullptr; }
	};
}

using namespace ArmyTestUtils;

/** Rule: at most MaxMembers members; a full army refuses the next one. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArmyCapTest, "GameSystems.Army.HoldsAtMostMaxMembers", Flags)
bool FArmyCapTest::RunTest(const FString& Parameters)
{
	FArmyTestWorld TestWorld;
	AActor* Owner = TestWorld.Spawn();
	if (!TestNotNull(TEXT("Owner"), Owner))
	{
		return false;
	}
	UArmyComponent* Army = NewObject<UArmyComponent>(Owner);
	Army->MaxMembers = 10;
	for (int32 Index = 0; Index < 10; ++Index)
	{
		TestTrue(FString::Printf(TEXT("Member %d joins"), Index + 1), Army->AddMember(TestWorld.Spawn()));
	}
	TestTrue(TEXT("10 of 10: full"), Army->IsFull());
	TestFalse(TEXT("The 11th is refused"), Army->AddMember(TestWorld.Spawn()));
	TestEqual(TEXT("Still 10"), Army->GetNumMembers(), 10);
	TestEqual(TEXT("No free place"), Army->GetFreePlaces(), 0);
	return true;
}

/** Rule: an actor is in the roster once; removing a member frees its place. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArmyRemoveTest, "GameSystems.Army.RemovingFreesAPlace", Flags)
bool FArmyRemoveTest::RunTest(const FString& Parameters)
{
	FArmyTestWorld TestWorld;
	AActor* Owner = TestWorld.Spawn();
	AActor* A = TestWorld.Spawn();
	AActor* B = TestWorld.Spawn();
	if (!TestNotNull(TEXT("Owner"), Owner) || !TestNotNull(TEXT("A"), A) || !TestNotNull(TEXT("B"), B))
	{
		return false;
	}
	UArmyComponent* Army = NewObject<UArmyComponent>(Owner);
	Army->MaxMembers = 1;
	TestTrue(TEXT("A joins"), Army->AddMember(A));
	TestFalse(TEXT("A again: refused"), Army->AddMember(A));
	TestFalse(TEXT("B: army full"), Army->AddMember(B));
	TestTrue(TEXT("A is a member"), Army->IsMember(A));
	TestTrue(TEXT("A removed"), Army->RemoveMember(A));
	TestFalse(TEXT("A removed twice: nothing"), Army->RemoveMember(A));
	TestTrue(TEXT("B now fits"), Army->AddMember(B));
	const TArray<AActor*> Members = Army->GetMembers();
	TestTrue(TEXT("Only B is left"), Members.Num() == 1 && Members[0] == B);
	return true;
}

/** Rule: a destroyed member no longer counts. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArmyDestroyedTest, "GameSystems.Army.DestroyedMemberFreesItsPlace", Flags)
bool FArmyDestroyedTest::RunTest(const FString& Parameters)
{
	FArmyTestWorld TestWorld;
	AActor* Owner = TestWorld.Spawn();
	AActor* A = TestWorld.Spawn();
	AActor* B = TestWorld.Spawn();
	if (!TestNotNull(TEXT("Owner"), Owner) || !TestNotNull(TEXT("A"), A) || !TestNotNull(TEXT("B"), B))
	{
		return false;
	}
	UArmyComponent* Army = NewObject<UArmyComponent>(Owner);
	Army->MaxMembers = 1;
	Army->AddMember(A);
	A->Destroy();
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	TestEqual(TEXT("The destroyed member is gone"), Army->GetNumMembers(), 0);
	TestTrue(TEXT("Its place is free"), Army->AddMember(B));
	return true;
}

/** Rules: 3 command groups; a member can be in several, or none; no size limit; leaving the army leaves the groups;
 *  selecting the selected group again clears the selection. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArmyGroupsTest, "GameSystems.Army.CommandGroups", Flags)
bool FArmyGroupsTest::RunTest(const FString& Parameters)
{
	FArmyTestWorld TestWorld;
	AActor* Owner = TestWorld.Spawn();
	AActor* A = TestWorld.Spawn();
	AActor* B = TestWorld.Spawn();
	AActor* Outsider = TestWorld.Spawn();
	if (!TestNotNull(TEXT("Owner"), Owner) || !TestNotNull(TEXT("A"), A) || !TestNotNull(TEXT("B"), B))
	{
		return false;
	}
	UArmyComponent* Army = NewObject<UArmyComponent>(Owner);
	TestEqual(TEXT("3 groups"), Army->NumGroups, 3);
	Army->AddMember(A);
	Army->AddMember(B);

	TestTrue(TEXT("A joins group 0"), Army->SetInGroup(A, 0, true));
	TestTrue(TEXT("A joins group 2 too"), Army->SetInGroup(A, 2, true));
	TestFalse(TEXT("Again: nothing changes"), Army->SetInGroup(A, 0, true));
	TestTrue(TEXT("A is in groups 0 and 2"), Army->GetGroupsOf(A) == TArray<int32>({ 0, 2 }));
	TestTrue(TEXT("B is in none"), Army->GetGroupsOf(B).IsEmpty());
	TestFalse(TEXT("Group 3 does not exist"), Army->SetInGroup(A, 3, true));
	TestFalse(TEXT("A non-member joins no group"), Army->SetInGroup(Outsider, 0, true));
	Army->SetInGroup(B, 0, true);
	TestEqual(TEXT("Group 0 has both (no size limit)"), Army->GetGroupMembers(0).Num(), 2);

	TestTrue(TEXT("A leaves group 0"), Army->SetInGroup(A, 0, false));
	TestFalse(TEXT("No longer in it"), Army->IsInGroup(A, 0));
	TestTrue(TEXT("Cleared"), Army->ClearGroupsOf(A));
	TestTrue(TEXT("A in no group"), Army->GetGroupsOf(A).IsEmpty());

	Army->RemoveMember(B);
	TestTrue(TEXT("Group 0 empty once B left the army"), Army->GetGroupMembers(0).IsEmpty());
	Army->AddMember(B);
	TestFalse(TEXT("B comes back in no group"), Army->IsInGroup(B, 0));

	TestEqual(TEXT("Nothing selected"), Army->GetSelectedGroup(), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("Select group 1"), Army->SelectGroup(1), 1);
	TestEqual(TEXT("Select group 1 again: cleared"), Army->SelectGroup(1), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArmyGroupOrdersTest, "GameSystems.Army.GroupOrders", Flags)
bool FArmyGroupOrdersTest::RunTest(const FString& Parameters)
{
	FArmyTestWorld TestWorld;
	AActor* Owner = TestWorld.Spawn();
	AActor* A = TestWorld.Spawn();
	AActor* B = TestWorld.Spawn();
	AActor* C = TestWorld.Spawn();
	AActor* Foe = TestWorld.Spawn();
	if (!TestNotNull(TEXT("Owner"), Owner) || !A || !B || !C || !Foe)
	{
		return false;
	}
	UArmyComponent* Army = NewObject<UArmyComponent>(Owner);
	Army->AddMember(A);
	Army->AddMember(B);
	Army->AddMember(C);
	Army->SetInGroup(A, 0, true);
	Army->SetInGroup(B, 0, true);
	Army->SetInGroup(B, 1, true);

	// Group I attacks Foe: A and B get it, C (no group) does not.
	TestEqual(TEXT("Attack reaches the 2 members of group I"), Army->IssueGroupOrder(0, EArmyOrder::Attack, Foe, FVector::ZeroVector), 2);
	TestTrue(TEXT("A attacks Foe"), Army->GetOrderOf(A).Order == EArmyOrder::Attack && Army->GetOrderOf(A).Target.Get() == Foe);
	TestTrue(TEXT("C has no order"), Army->GetOrderOf(C).Order == EArmyOrder::None);

	// Group II moves: B (in I and II) follows the last order, A keeps attacking.
	const FVector Place(500.f, 0.f, 0.f);
	TestEqual(TEXT("Move reaches the member of group II"), Army->IssueGroupOrder(1, EArmyOrder::Move, nullptr, Place), 1);
	TestTrue(TEXT("B moves to the place"), Army->GetOrderOf(B).Order == EArmyOrder::Move && Army->GetOrderOf(B).Location.Equals(Place));
	TestTrue(TEXT("A still attacks"), Army->GetOrderOf(A).Order == EArmyOrder::Attack);

	// Done, or leaving the army: the order is forgotten.
	TestTrue(TEXT("A drops its order"), Army->ClearOrderOf(A));
	TestTrue(TEXT("A has no order"), Army->GetOrderOf(A).Order == EArmyOrder::None);
	Army->RemoveMember(B);
	TestTrue(TEXT("B left: no order"), Army->GetOrderOf(B).Order == EArmyOrder::None);
	TestEqual(TEXT("An empty group: nobody gets it"), Army->IssueGroupOrder(2, EArmyOrder::Protect, nullptr, FVector::ZeroVector), 0);
	TestEqual(TEXT("No such group"), Army->IssueGroupOrder(7, EArmyOrder::Protect, nullptr, FVector::ZeroVector), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
