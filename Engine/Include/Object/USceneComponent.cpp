#include "EnginePCH.h"
#include "Object/USceneComponent.h"

USceneComponent::USceneComponent() : m_pAttachParent(nullptr) 
{
}

USceneComponent::~USceneComponent()
{
    if (m_pAttachParent)
    {
        m_pAttachParent->m_Children.Remove(this);
    }

    for (USceneComponent* Child : m_Children)
    {
        Child->m_RelativeTransform = Child->GetWorldTransform();
        Child->m_pAttachParent = nullptr;
    }
}

FTransform2D USceneComponent::GetWorldTransform() const
{
    if (!m_pAttachParent)
    {
        return m_RelativeTransform;
    }

    const FTransform2D ParentTransform = m_pAttachParent->GetWorldTransform();
    return FTransform2D(
        ParentTransform.TransformPoint(m_RelativeTransform.m_Location),
        ParentTransform.m_Rotation + m_RelativeTransform.m_Rotation,
        FVector2D(ParentTransform.m_Scale.m_X * m_RelativeTransform.m_Scale.m_X,
            ParentTransform.m_Scale.m_Y * m_RelativeTransform.m_Scale.m_Y));
}

void USceneComponent::AddWorldOffset(const FVector2D& Delta)
{
    m_RelativeTransform.m_Location += m_pAttachParent
        ? m_pAttachParent->GetWorldTransform().InverseTransformDirection(Delta)
        : Delta;
}

USceneComponent& USceneComponent::GetOwnerAttachmentRoot()
{
    USceneComponent* Root = this;
    while (Root->m_pAttachParent && Root->m_pAttachParent->GetOwner() == GetOwner())
    {
        Root = Root->m_pAttachParent;
    }
    return *Root;
}

void USceneComponent::SetAttachParent(USceneComponent* Parent)
{
    if (m_pAttachParent == Parent)
    {
        return;
    }

    for (const USceneComponent* Ancestor = Parent; Ancestor; Ancestor = Ancestor->m_pAttachParent)
    {
        if (Ancestor == this)
        {
            return;
        }
    }

    if (m_pAttachParent)
    {
        m_pAttachParent->m_Children.Remove(this);
    }
    m_pAttachParent = Parent;

    if (Parent)
    {
        Parent->m_Children.Add(this);
    }
}
