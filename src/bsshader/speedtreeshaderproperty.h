
// @fnv 0x00407840
unsigned int TESPackage::GetRefCount()
{
    return uiRefCount;
}
// @fnv 0x008d83e0
// pdb: BSTreeNode::GetModel | BSTreeNode.obj | debug, vtable slot, medium
BSTreeModel* BSTreeNode::GetModelFilePath()
{
#if defined(GEKKO)
    // Codex: use the direct active field exposed by the Wii layout in BSTreeNode.
    return m_spModel.operator->();
#else
    return reinterpret_cast<BSTreeModel*>(model.operator->());
#endif
}
