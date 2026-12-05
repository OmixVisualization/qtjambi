/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
** GNU Lesser General Public License Usage
** This file may be used under the terms of the GNU Lesser
** General Public License version 2.1 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU Lesser General Public License version 2.1 requirements
** will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 3.0 as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU General Public License version 3.0 requirements will be
** met: http://www.gnu.org/copyleft/gpl.html.
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

#include "pch_p.h"
#include "qtjambi_cast.h"
#include "containeraccess_export_map.h"
#include "containeraccess_export_list.h"
#include "containeraccess_export_bytearraylist.h"
#include "containeraccess_export_stringlist.h"

QT_WARNING_DISABLE_GCC("-Winaccessible-base")
QT_WARNING_DISABLE_CLANG("-Winaccessible-base")

QSharedPointer<AutoMapAccess> getMapAccess(const QtPrivate::QMetaTypeInterface *iface){
    return findContainerAccess(QMetaType(iface)).staticCast<AutoMapAccess>();
}
void AutoMapAccess::defaultCtr(const QtPrivate::QMetaTypeInterface *iface, void *ptr){
    if(QSharedPointer<class AutoMapAccess> access = getMapAccess(iface)){
        access->constructContainer(ptr);
    }
}
void AutoMapAccess::copyCtr(const QtPrivate::QMetaTypeInterface *iface, void *ptr, const void *other){
    if(QSharedPointer<class AutoMapAccess> access = getMapAccess(iface)){
        access->constructContainer(ptr, other);
    }
}
void AutoMapAccess::moveCtr(const QtPrivate::QMetaTypeInterface *iface, void *ptr, void *other){
    if(QSharedPointer<class AutoMapAccess> access = getMapAccess(iface)){
        access->constructContainer(ptr, other);
    }
}
void AutoMapAccess::dtor(const QtPrivate::QMetaTypeInterface *iface, void *ptr){
    if(QSharedPointer<class AutoMapAccess> access = getMapAccess(iface)){
        access->destructContainer(ptr);
    }
}
bool AutoMapAccess::equalsFn(const QtPrivate::QMetaTypeInterface *iface, const void *ptr1, const void *ptr2){
    if(QSharedPointer<class AutoMapAccess> access = getMapAccess(iface)){
        return access->equal(ptr1, ptr2);
    }
    return false;
}
void AutoMapAccess::debugStreamFn(const QtPrivate::QMetaTypeInterface *iface, QDebug &s, const void *ptr){
    if(QSharedPointer<class AutoMapAccess> access = getMapAccess(iface)){
        access->debugStream(s, ptr);
    }
}
void AutoMapAccess::dataStreamOutFn(const QtPrivate::QMetaTypeInterface *iface, QDataStream &s, const void *ptr){
    if(QSharedPointer<class AutoMapAccess> access = getMapAccess(iface)){
        access->dataStreamOut(s, ptr);
    }
}
void AutoMapAccess::dataStreamInFn(const QtPrivate::QMetaTypeInterface *iface, QDataStream &s, void *ptr){
    if(QSharedPointer<class AutoMapAccess> access = getMapAccess(iface)){
        access->dataStreamIn(s, ptr);
    }
}

void* AutoMapAccess::constructContainer(JNIEnv*, void* result, const ContainerAndAccessInfo& container) {
    return constructContainer(result, container.container);
}

void* AutoMapAccess::constructContainer(void* result, void* container) {
    const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container);
    return new(result) MapDataPointer(std::move(d));
}

AutoMapAccess::key_iterator AutoMapAccess::keyBegin(const void* container) {
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        return key_iterator(begin(*d), m_offset1);
    }else{
        return {};
    }
}

AutoMapAccess::key_iterator AutoMapAccess::keyEnd(const void* container) {
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        return key_iterator(end(*d), m_offset1);
    }else{
        return {};
    }
}

AutoMapAccess::const_key_value_iterator AutoMapAccess::keyValueBegin(const void* container) {
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        return const_key_value_iterator(begin(*d), m_offset1, m_offset2);
    }else{
        return {};
    }
}

AutoMapAccess::const_key_value_iterator AutoMapAccess::keyValueEnd(const void* container) {
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        return const_key_value_iterator(end(*d), m_offset1, m_offset2);
    }else{
        return {};
    }
}

AutoMapAccess::key_value_iterator AutoMapAccess::keyValueBegin(void* container) {
    if(MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container)){
        detach(d);
        return key_value_iterator(begin(*d), m_offset1, m_offset2);
    }else{
        return {};
    }
}

AutoMapAccess::key_value_iterator AutoMapAccess::keyValueEnd(void* container) {
    if(MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container)){
        detach(d);
        return key_value_iterator(end(*d), m_offset1, m_offset2);
    }else{
        return {};
    }
}

AutoMapAccess::const_iterator AutoMapAccess::begin(const void* container) {
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        return const_iterator(begin(*d), m_offset1, m_offset2);
    }else{
        return {};
    }
}

AutoMapAccess::const_iterator AutoMapAccess::end(const void* container) {
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        return const_iterator(end(*d), m_offset1, m_offset2);
    }else{
        return {};
    }
}

AutoMapAccess::iterator AutoMapAccess::begin(void* container) {
    if(MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container)){
        detach(d);
        return iterator(begin(*d), m_offset1, m_offset2);
    }else{
        return {};
    }
}

AutoMapAccess::iterator AutoMapAccess::end(void* container) {
    if(MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container)){
        detach(d);
        return iterator(end(*d), m_offset1, m_offset2);
    }else{
        return {};
    }
}

void AutoMapAccess::dataStreamOut(QDataStream &s, const void *ptr){
    QtPrivate::writeAssociativeContainer(s, ConstContainer{ptr, this});
}

void AutoMapAccess::dataStreamIn(QDataStream &s, void *ptr){
    Container container(ptr, this);
    QtPrivate::readAssociativeContainer(s, container);
}

void AutoMapAccess::debugStream(QDebug &dbg, const void *ptr){
    QtPrivate::printAssociativeContainer(dbg, "QMap", ConstContainer{ptr, this});
}

char* AutoMapAccess::TreeNode::data(qsizetype offset){
    return reinterpret_cast<char*>(this)+offset;
}

const char* AutoMapAccess::TreeNode::data(qsizetype offset) const{
    return reinterpret_cast<const char*>(this)+offset;
}

AutoMapAccess::extended_iterator::extended_iterator(const void* _container, const QSharedPointer<class AutoMapAccess>& _access, AutoMapAccess::TreeNode* _node) : node_iterator(_node), container(_container), access(_access) {
}

AutoMapAccess::extended_iterator::extended_iterator(const void* _container, const QSharedPointer<class AutoMapAccess>& _access, const node_iterator& other) : node_iterator(other), container(_container), access(_access) {
}

AutoMapAccess::node_iterator::node_iterator(AutoMapAccess::TreeNode* _node) : node(_node) {
}

AutoMapAccess::node_iterator::node_iterator(const node_iterator& other) : node(other.node) {
}

AutoMapAccess::TreeNode* AutoMapAccess::node_iterator::operator->() const{
    return node;
}

AutoMapAccess::TreeNode& AutoMapAccess::node_iterator::operator*() const{
    Q_ASSERT(node);
    return *node;
}

AutoMapAccess::node_iterator& AutoMapAccess::node_iterator::operator++(){
    if(node)
        node = next(node);
    return *this;
}
AutoMapAccess::node_iterator AutoMapAccess::node_iterator::operator++(int){
    node_iterator iter(*this);
    ++*this;
    return iter;
}

AutoMapAccess::node_iterator& AutoMapAccess::node_iterator::operator--(){
    if(node)
        node = prev(node);
    return *this;
}
AutoMapAccess::node_iterator AutoMapAccess::node_iterator::operator--(int){
    node_iterator iter(*this);
    --*this;
    return iter;
}

AutoMapAccess::iterator::iterator(node_iterator iter, size_t offset1, size_t offset2)
    : m_iter(iter), m_offset1(offset1), m_offset2(offset2){}

AutoMapAccess::iterator& AutoMapAccess::iterator::operator++(){
    ++m_iter;
    return *this;
}
AutoMapAccess::iterator AutoMapAccess::iterator::operator++(int){
    iterator _this = *this;
    ++m_iter;
    return _this;
}
AutoMapAccess::iterator& AutoMapAccess::iterator::operator--(){
    --m_iter;
    return *this;
}
AutoMapAccess::iterator AutoMapAccess::iterator::operator--(int){
    iterator _this = *this;
    --m_iter;
    return _this;
}
bool AutoMapAccess::iterator::operator==(const iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::iterator::operator==(const key_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::iterator::operator==(const const_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::iterator::operator==(const key_value_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::iterator::operator==(const const_key_value_iterator& right) const{
    return m_iter==right.m_iter;
}
const char& AutoMapAccess::iterator::key()const{
    return *m_iter->data(m_offset1);
}
const char& AutoMapAccess::iterator::value()const{
    return *m_iter->data(m_offset2);
}
char& AutoMapAccess::iterator::key(){
    return *m_iter->data(m_offset1);
}
char& AutoMapAccess::iterator::value(){
    return *m_iter->data(m_offset2);
}

AutoMapAccess::const_iterator::const_iterator(node_iterator iter, size_t offset1, size_t offset2)
    : m_iter(iter), m_offset1(offset1), m_offset2(offset2){}

AutoMapAccess::const_iterator::const_iterator(const iterator& other)
    : m_iter(other.m_iter), m_offset1(other.m_offset1), m_offset2(other.m_offset2){
}

AutoMapAccess::const_iterator& AutoMapAccess::const_iterator::operator++(){
    ++m_iter;
    return *this;
}
AutoMapAccess::const_iterator AutoMapAccess::const_iterator::operator++(int){
    const_iterator _this = *this;
    ++m_iter;
    return _this;
}
AutoMapAccess::const_iterator& AutoMapAccess::const_iterator::operator--(){
    --m_iter;
    return *this;
}
AutoMapAccess::const_iterator AutoMapAccess::const_iterator::operator--(int){
    const_iterator _this = *this;
    --m_iter;
    return _this;
}
bool AutoMapAccess::const_iterator::operator==(const const_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::const_iterator::operator==(const key_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::const_iterator::operator==(const iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::const_iterator::operator==(const key_value_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::const_iterator::operator==(const const_key_value_iterator& right) const{
    return m_iter==right.m_iter;
}
const char& AutoMapAccess::const_iterator::key()const{
    return *m_iter->data(m_offset1);
}
const char& AutoMapAccess::const_iterator::value()const{
    return *m_iter->data(m_offset2);
}

AutoMapAccess::key_iterator::key_iterator(node_iterator iter, size_t offset1)
    : m_iter(iter), m_offset1(offset1){}

AutoMapAccess::key_iterator& AutoMapAccess::key_iterator::operator++(){
    ++m_iter;
    return *this;
}
AutoMapAccess::key_iterator AutoMapAccess::key_iterator::operator++(int){
    key_iterator _this = *this;
    ++m_iter;
    return _this;
}
AutoMapAccess::key_iterator& AutoMapAccess::key_iterator::operator--(){
    --m_iter;
    return *this;
}
AutoMapAccess::key_iterator AutoMapAccess::key_iterator::operator--(int){
    key_iterator _this = *this;
    --m_iter;
    return _this;
}
bool AutoMapAccess::key_iterator::operator==(const key_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::key_iterator::operator==(const const_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::key_iterator::operator==(const iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::key_iterator::operator==(const key_value_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::key_iterator::operator==(const const_key_value_iterator& right) const{
    return m_iter==right.m_iter;
}
const char& AutoMapAccess::key_iterator::operator*()const{
    return *m_iter->data(m_offset1);
}

AutoMapAccess::key_value_iterator::key_value_iterator(node_iterator iter, size_t offset1, size_t offset2)
    : m_iter(iter), m_offset1(offset1), m_offset2(offset2){}

AutoMapAccess::key_value_iterator& AutoMapAccess::key_value_iterator::operator++(){
    ++m_iter;
    return *this;
}
AutoMapAccess::key_value_iterator AutoMapAccess::key_value_iterator::operator++(int){
    key_value_iterator _this = *this;
    ++m_iter;
    return _this;
}
AutoMapAccess::key_value_iterator& AutoMapAccess::key_value_iterator::operator--(){
    --m_iter;
    return *this;
}
AutoMapAccess::key_value_iterator AutoMapAccess::key_value_iterator::operator--(int){
    key_value_iterator _this = *this;
    --m_iter;
    return _this;
}
bool AutoMapAccess::key_value_iterator::operator==(const iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::key_value_iterator::operator==(const key_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::key_value_iterator::operator==(const const_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::key_value_iterator::operator==(const key_value_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::key_value_iterator::operator==(const const_key_value_iterator& right) const{
    return m_iter==right.m_iter;
}
std::pair<const char&,const char&> AutoMapAccess::key_value_iterator::operator*()const{
    return {*m_iter->data(m_offset1),*m_iter->data(m_offset2)};
}
std::pair<const char&,char&> AutoMapAccess::key_value_iterator::operator*(){
    return {*m_iter->data(m_offset1),*m_iter->data(m_offset2)};
}

AutoMapAccess::const_key_value_iterator::const_key_value_iterator(node_iterator iter, size_t offset1, size_t offset2)
    : m_iter(iter), m_offset1(offset1), m_offset2(offset2){}

AutoMapAccess::const_key_value_iterator::const_key_value_iterator(const key_value_iterator& other)
    : m_iter(other.m_iter), m_offset1(other.m_offset1), m_offset2(other.m_offset2){}

AutoMapAccess::const_key_value_iterator& AutoMapAccess::const_key_value_iterator::operator++(){
    ++m_iter;
    return *this;
}
AutoMapAccess::const_key_value_iterator AutoMapAccess::const_key_value_iterator::operator++(int){
    const_key_value_iterator _this = *this;
    ++m_iter;
    return _this;
}
AutoMapAccess::const_key_value_iterator& AutoMapAccess::const_key_value_iterator::operator--(){
    --m_iter;
    return *this;
}
AutoMapAccess::const_key_value_iterator AutoMapAccess::const_key_value_iterator::operator--(int){
    const_key_value_iterator _this = *this;
    --m_iter;
    return _this;
}
bool AutoMapAccess::const_key_value_iterator::operator==(const const_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::const_key_value_iterator::operator==(const key_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::const_key_value_iterator::operator==(const iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::const_key_value_iterator::operator==(const key_value_iterator& right) const{
    return m_iter==right.m_iter;
}
bool AutoMapAccess::const_key_value_iterator::operator==(const const_key_value_iterator& right) const{
    return m_iter==right.m_iter;
}
std::pair<const char&,const char&> AutoMapAccess::const_key_value_iterator::operator*()const{
    return {*m_iter->data(m_offset1),*m_iter->data(m_offset2)};
}

bool AutoMapAccess::node_iterator::operator==(const node_iterator& right) const{
    if(node==nullptr){
        if(right.node==nullptr
#if defined(Q_CC_MSVC)
            || !right.node->isNil
#endif
            ){
            return true;
        }
    }
    if(right.node==nullptr){
        if(node==nullptr
#if defined(Q_CC_MSVC)
            || !right.node->isNil
#endif
            ){
            return true;
        }
    }
    return node==right.node;
}
bool AutoMapAccess::node_iterator::operator!=(const node_iterator& right) const{
    return !operator==(right.node);
}

AutoMapAccess::TreeNode* AutoMapAccess::node_iterator::next(TreeNode* node){
#if defined(Q_CC_MSVC)
    if (node->right->isNil) {
        TreeNode* rnode{nullptr};
        while (!(rnode = node->parent)->isNil && node == rnode->right) {
            node = rnode;
        }
        node = rnode;
    } else {
        node = AutoMapAccess::treeMin(node->right);
    }
    return node;
#elif defined(_LIBCPP_VERSION)
    return reinterpret_cast<TreeNode*>(std::__tree_next_iter<std::__tree_node_base<void*>*>(reinterpret_cast<std::__tree_node_base<void*>*>(node)));
#elif defined(__GLIBCXX__)
    return reinterpret_cast<TreeNode*>(std::_Rb_tree_increment(reinterpret_cast<std::_Rb_tree_node_base*>(node)));
#endif
}

AutoMapAccess::TreeNode* AutoMapAccess::node_iterator::prev(TreeNode* node){
#if defined(Q_CC_MSVC)
    if (node->isNil) {
        node = node->right;
    } else if (node->left->isNil) {
        TreeNode* lnode{nullptr};
        while (!(lnode = node->parent)->isNil && node == lnode->left) {
            node = lnode;
        }

        if (!node->isNil) {
            node = lnode;
        }
    } else {
        node = AutoMapAccess::treeMax(node->left);
    }
    return node;
#elif defined(_LIBCPP_VERSION)
    return reinterpret_cast<TreeNode*>(std::__tree_prev_iter<std::__tree_node_base<void*>*>(reinterpret_cast<std::__tree_node_base<void*>*>(node)));
#elif defined(__GLIBCXX__)
    return reinterpret_cast<TreeNode*>(std::_Rb_tree_decrement(reinterpret_cast<std::_Rb_tree_node_base*>(node)));
#endif
}

std::pair<const QtPrivate::QMetaTypeInterface *,const QtPrivate::QMetaTypeInterface *> AutoMapAccess::metaTypes(){
    return {m_keyMetaType.iface(), m_valueMetaType.iface()};
}

qsizetype AutoMapAccess::erase(MapData& data, const void* key){
    return erase(data, eqrange(data, key));
}

qsizetype AutoMapAccess::erase(MapData& data, const void* key, const void* value){
    node_iterator i = find(data, key);
    node_iterator end1 = end(data);
    // check for the end before reading the key: the end node carries no key
    while(i != end1 && m_keyMetaType.equals(key, i->data(m_offset1))){
        if(m_valueMetaType.equals(value, i->data(m_offset2))){
            erase(data, i);
            return 1 + erase(data, key, value);
        }
        ++i;
    }
    return 0;
}

qsizetype AutoMapAccess::erase(MapData& data, QPair<TreeNode*,TreeNode*> pair){
    const node_iterator first = pair.first;
    const node_iterator last = pair.second;
    const auto count = static_cast<qsizetype>(std::distance(first, last));
    erase(data, first, last);
    return count;
}

void AutoMapAccess::destroy(TreeNode* node){
#if defined(Q_CC_MSVC)
    if(!node->isNil)
#endif
    {
        void* value = node->data(m_offset2);
        m_valueMetaType.destruct(value);
        void* key = node->data(m_offset1);
        m_keyMetaType.destruct(key);
    }
    if (m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
#ifdef __cpp_sized_deallocation
        operator delete(node, m_size, std::align_val_t(m_align));
#else
        operator delete(node, std::align_val_t(m_align));
#endif
    } else {
#ifdef __cpp_sized_deallocation
        operator delete(node, m_size);
#else
        operator delete(node);
#endif
    }
}

AutoMapAccess::TreeNode* AutoMapAccess::extract(MapData& data, node_iterator where){
    TreeNode* erasednode = where.data(); // node to erase
#if defined(Q_CC_MSVC)
    ++where; // save successor iterator for return

    TreeNode* fixnode{nullptr}; // the node to recolor as needed
    TreeNode* fixnodeparent{nullptr}; // parent of _Fixnode (which may be nil)
    TreeNode* pnode = erasednode;

    if (pnode->left->isNil) {
        fixnode = pnode->right; // stitch up right subtree
    } else if (pnode->right->isNil) {
        fixnode = pnode->left; // stitch up left subtree
    } else { // two subtrees, must lift successor node to replace erased
        pnode   = &*where; // _Pnode is successor node
        fixnode = pnode->right; // _Fixnode is only subtree
    }

    if (pnode == erasednode) { // at most one subtree, relink it
        fixnodeparent = erasednode->parent;
        if (!fixnode->isNil) {
            fixnode->parent = fixnodeparent; // link up
        }

        if (data.head->parent == erasednode) {
            data.head->parent = fixnode; // link down from root
        } else if (fixnodeparent->left == erasednode) {
            fixnodeparent->left = fixnode; // link down to left
        } else {
            fixnodeparent->right = fixnode; // link down to right
        }

        if (data.head->left == erasednode) {
            data.head->left = fixnode->isNil ? fixnodeparent // smallest is parent of erased node
                                             : treeMin(fixnode); // smallest in relinked subtree
        }

        if (data.head->right == erasednode) {
            data.head->right = fixnode->isNil ? fixnodeparent // largest is parent of erased node
                                              : treeMax(fixnode); // largest in relinked subtree
        }
    } else { // erased has two subtrees, _Pnode is successor to erased
        erasednode->left->parent = pnode; // link left up
        pnode->left               = erasednode->left; // link successor down

        if (pnode == erasednode->right) {
            fixnodeparent = pnode; // successor is next to erased
        } else { // successor further down, link in place of erased
            fixnodeparent = pnode->parent; // parent is successor's
            if (!fixnode->isNil) {
                fixnode->parent = fixnodeparent; // link fix up
            }

            fixnodeparent->left        = fixnode; // link fix down
            pnode->right               = erasednode->right; // link next down
            erasednode->right->parent = pnode; // right up
        }

        if (data.head->parent == erasednode) {
            data.head->parent = pnode; // link down from root
        } else if (erasednode->parent->left == erasednode) {
            erasednode->parent->left = pnode; // link down to left
        } else {
            erasednode->parent->right = pnode; // link down to right
        }

        pnode->parent = erasednode->parent; // link successor up
        std::swap(pnode->color, erasednode->color); // recolor it
    }

    if (erasednode->color == Black) { // erasing black link, must recolor/rebalance tree
        for (; fixnode != data.head->parent && fixnode->color == Black; fixnodeparent = fixnode->parent) {
            if (fixnode == fixnodeparent->left) { // fixup left subtree
                pnode = fixnodeparent->right;
                if (pnode->color == Red) { // rotate red up from right subtree
                    pnode->color         = Black;
                    fixnodeparent->color = Red;
                    rotateLeft(data, fixnodeparent);
                    pnode = fixnodeparent->right;
                }

                if (pnode->isNil) {
                    fixnode = fixnodeparent; // shouldn't happen
                } else if (pnode->left->color == Black
                           && pnode->right->color == Black) { // redden right subtree with black children
                    pnode->color = Red;
                    fixnode       = fixnodeparent;
                } else { // must rearrange right subtree
                    if (pnode->right->color == Black) { // rotate red up from left sub-subtree
                        pnode->left->color = Black;
                        pnode->color        = Red;
                        rotateRight(data, pnode);
                        pnode = fixnodeparent->right;
                    }

                    pnode->color         = fixnodeparent->color;
                    fixnodeparent->color = Black;
                    pnode->right->color = Black;
                    rotateLeft(data, fixnodeparent);
                    break; // tree now recolored/rebalanced
                }
            } else { // fixup right subtree
                pnode = fixnodeparent->left;
                if (pnode->color == Red) { // rotate red up from left subtree
                    pnode->color         = Black;
                    fixnodeparent->color = Red;
                    rotateRight(data, fixnodeparent);
                    pnode = fixnodeparent->left;
                }

                if (pnode->isNil) {
                    fixnode = fixnodeparent; // shouldn't happen
                } else if (pnode->right->color == Black
                           && pnode->left->color == Black) { // redden left subtree with black children
                    pnode->color = Red;
                    fixnode       = fixnodeparent;
                } else { // must rearrange left subtree
                    if (pnode->left->color == Black) { // rotate red up from right sub-subtree
                        pnode->right->color = Black;
                        pnode->color         = Red;
                        rotateLeft(data, pnode);
                        pnode = fixnodeparent->left;
                    }

                    pnode->color         = fixnodeparent->color;
                    fixnodeparent->color = Black;
                    pnode->left->color  = Black;
                    rotateRight(data, fixnodeparent);
                    break; // tree now recolored/rebalanced
                }
            }
        }

        fixnode->color = Black; // stopping node is black
    }
#elif defined(_LIBCPP_VERSION)
    node_iterator __r(where);
    ++__r;
    if (data.begin == where.data())
        data.begin = __r.data();
    std::__tree_remove(reinterpret_cast<std::__tree_node_base<void*>*>(data.header.left),
                         reinterpret_cast<std::__tree_node_base<void*>*>(where.data()));
    erasednode = where.data();
#elif defined(__GLIBCXX__)
    TreeNode* header = &data.header;
    erasednode = reinterpret_cast<TreeNode*>(std::_Rb_tree_rebalance_for_erase(reinterpret_cast<std::_Rb_tree_node_base*>(erasednode), *reinterpret_cast<std::_Rb_tree_node_base*>(header)));
#endif

    if (0 < data.size) {
        --data.size;
    }

    return erasednode;
}

void AutoMapAccess::eraseTree(MapData& data, TreeNode* node){
#if defined(Q_CC_MSVC)
    while (node && !node->isNil) {
#else
    while (node) {
#endif
        eraseTree(data, node->right);
        destroy(std::exchange(node, node->left));
    }
}

#if defined(Q_CC_MSVC)
AutoMapAccess::TreeNode* AutoMapAccess::treeMax(TreeNode* node) {
    while (!node->right->isNil) {
        node = node->right;
    }

    return node;
}

AutoMapAccess::TreeNode* AutoMapAccess::treeMin(TreeNode* node) {
    while (!node->left->isNil) {
        node = node->left;
    }
    return node;
}

void AutoMapAccess::rotateLeft(MapData& data, TreeNode* node){
    TreeNode* pnode    = node->right;
    node->right = pnode->left;

    if (!pnode->left->isNil) {
        pnode->left->parent = node;
    }

    pnode->parent = node->parent;

    if (node == data.head->parent) {
        data.head->parent = pnode;
    } else if (node == node->parent->left) {
        node->parent->left = pnode;
    } else {
        node->parent->right = pnode;
    }

    pnode->left       = node;
    node->parent = pnode;
}

void AutoMapAccess::rotateRight(MapData& data, TreeNode* node){
    TreeNode* pnode   = node->left;
    node->left = pnode->right;

    if (!pnode->right->isNil) {
        pnode->right->parent = node;
    }

    pnode->parent = node->parent;

    if (node == data.head->parent) {
        data.head->parent = pnode;
    } else if (node == node->parent->right) {
        node->parent->right = pnode;
    } else {
        node->parent->left = pnode;
    }

    pnode->right      = node;
    node->parent = pnode;
}

void AutoMapAccess::orphanPtr(MapData& data, const TreeNode* node) {
#if _ITERATOR_DEBUG_LEVEL == 2
    std::_Lockit _Lock(_LOCK_DEBUG);
    struct const_iterator : std::_Iterator_base12{
        const TreeNode* _Ptr;
    };
    QSet<std::_Iterator_base12*> visited;
    std::_Iterator_base12** pnext = &data._Myproxy->_Myfirstiter;
    while (*pnext && !visited.contains(*pnext)) {
        visited.insert(*pnext);
        const TreeNode* pnextptr = reinterpret_cast<const_iterator&>(**pnext)._Ptr;
        if (pnextptr == data.head || (node != nullptr && pnextptr != node)) {
            pnext = &(*pnext)->_Mynextiter;
        } else { // orphan the iterator
            (*pnext)->_Myproxy = nullptr;
            *pnext             = (*pnext)->_Mynextiter;
        }
    }
#else // ^^^ _ITERATOR_DEBUG_LEVEL == 2 / _ITERATOR_DEBUG_LEVEL != 2 vvv
    (void) data;
    (void) node;
#endif // ^^^ _ITERATOR_DEBUG_LEVEL != 2 ^^^
}

#elif defined(_LIBCPP_VERSION)
AutoMapAccess::TreeNode*& AutoMapAccess::findLeafHigh(MapData& data, TreeEndNode*& parent, const void* key){
    TreeNode* __nd = data.header.left;
    if (__nd != nullptr)
    {
        while (true)
        {
            if (m_keyMetaType.compare(key, __nd->data(m_offset1))<0)
            {
                if (__nd->left != nullptr)
                    __nd = static_cast<TreeNode*>(__nd->left);
                else
                {
                    parent = static_cast<TreeEndNode*>(__nd);
                    return parent->left;
                }
            }
            else
            {
                if (__nd->right != nullptr)
                    __nd = static_cast<TreeNode*>(__nd->right);
                else
                {
                    parent = static_cast<TreeEndNode*>(__nd);
                    return __nd->right;
                }
            }
        }
    }
    parent = static_cast<TreeEndNode*>(&data.header);
    return parent->left;
}

AutoMapAccess::TreeNode*& AutoMapAccess::findLeafLow(MapData& data, TreeEndNode*& parent, const void* key){
    TreeNode* __nd = data.header.left;
    if (__nd != nullptr)
    {
        while (true)
        {
            if (m_keyMetaType.compare(__nd->data(m_offset1), key)<0)
            {
                if (__nd->right != nullptr)
                    __nd = static_cast<TreeNode*>(__nd->right);
                else
                {
                    parent = static_cast<TreeEndNode*>(__nd);
                    return __nd->right;
                }
            }
            else
            {
                if (__nd->left != nullptr)
                    __nd = static_cast<TreeNode*>(__nd->left);
                else
                {
                    parent = static_cast<TreeEndNode*>(__nd);
                    return parent->left;
                }
            }
        }
    }
    parent = static_cast<TreeEndNode*>(&data.header);
    return parent->left;
}

AutoMapAccess::TreeNode*& AutoMapAccess::findLeaf(MapData& data, node_iterator node, TreeEndNode*& parent, const void* key){
    if(!node.data())
        return findLeafHigh(data, parent, key);
    if (node == end(data) || !(m_keyMetaType.compare(node->data(m_offset1), key)<0))  // check before
    {
        // key <= *node
        node_iterator __prior = node;
        if (__prior == begin(data) || !(m_keyMetaType.compare(key, (--__prior)->data(m_offset1))<0))
        {
            // *prev(node) < key < *node
            if (node->left == nullptr)
            {
                parent = node.data();
                return parent->left;
            }
            else
            {
                parent = __prior.data();
                return __prior->right;
            }
        }
        // key <= *prev(node)
        return findLeafHigh(data, parent, key);
    }
    return findLeafLow(data, parent, key);
}

AutoMapAccess::TreeNode*& AutoMapAccess::findEqual(MapData& data, TreeEndNode*& parent, const void* key){
    TreeNode* __nd = data.header.left;
    TreeNode** __nd_ptr = &data.header.left;
    if (__nd != nullptr)
    {
        while (true)
        {
            if (m_keyMetaType.compare(key, __nd->data(m_offset1))<0)
            {
                if (__nd->left != nullptr) {
                    __nd_ptr = &__nd->left;
                    __nd = static_cast<TreeNode*>(__nd->left);
                } else {
                    parent = static_cast<TreeEndNode*>(__nd);
                    return parent->left;
                }
            }
            else if (m_keyMetaType.compare(__nd->data(m_offset1), key)<0)
            {
                if (__nd->right != nullptr) {
                    __nd_ptr = std::addressof(__nd->right);
                    __nd = static_cast<TreeNode*>(__nd->right);
                } else {
                    parent = static_cast<TreeEndNode*>(__nd);
                    return __nd->right;
                }
            }
            else
            {
                parent = static_cast<TreeEndNode*>(__nd);
                return *__nd_ptr;
            }
        }
    }
    parent = static_cast<TreeEndNode*>(&data.header);
    return parent->left;
}

AutoMapAccess::TreeNode*& AutoMapAccess::findEqualHint(MapData& data, node_iterator node, TreeEndNode*& parent, TreeNode*& dummy, const void* key){
    if(!node.data())
        return findEqual(data, parent, key);
    if (node == end(data) || m_keyMetaType.compare(key, node->data(m_offset1))<0)  // check before
    {
        // key < *node
        node_iterator __prior = node;
        if (__prior == begin(data) || m_keyMetaType.compare((--__prior)->data(m_offset1), key)<0)
        {
            // *prev(node) < key < *node
            if (node->left == nullptr)
            {
                parent = node.data();
                return parent->left;
            }
            else
            {
                parent = __prior.data();
                return __prior->right;
            }
        }
        // key <= *prev(node)
        return findEqual(data, parent, key);
    }
    else if (m_keyMetaType.compare(node->data(m_offset1), key)<0)  // check after
    {
        // *node < key
        node_iterator __next = std::next(node);
        if (__next == data.end() || m_keyMetaType.compare(key, __next->data(m_offset1))<0)
        {
            // *node < key < *std::next(node)
            if (node.data()->right == nullptr)
            {
                parent = node.data();
                return node.data()->right;
            }
            else
            {
                parent = node.data();
                return node.data()->left;
            }
        }
        // *next(node) <= key
        return findEqual(data, parent, key);
    }
    // else key == *node
    parent = node.data();
    dummy = node.data();
    return dummy;
}

#elif defined(__GLIBCXX__)

std::pair<AutoMapAccess::TreeNode*, AutoMapAccess::TreeNode*> AutoMapAccess::getInsertUniquePos(MapData& data, const void* key){
    typedef std::pair<TreeNode*, TreeNode*> Res;
    TreeNode* node = data.header.left;
    TreeNode* node2 = &data.header;
    bool isLess = true;
    while (node && node!=&data.header)
    {
        node2 = node;
        isLess = m_keyMetaType.compare(key, node->data(m_offset1))<0;
        node = isLess ? node->left : node->right;
    }
    node_iterator bgn = begin(data);
    node_iterator iter = node_iterator(node2);
    if (isLess)
    {
        if (iter == bgn)
            return Res(node, node2);
        else
            --iter;
    }
    if (m_keyMetaType.compare(iter->data(m_offset1), key)<0)
        return Res(node, node2);
    return Res(iter.data(), 0);
}

std::pair<AutoMapAccess::TreeNode*, AutoMapAccess::TreeNode*> AutoMapAccess::getInsertHintUniquePos(MapData& data, TreeNode* node, const void* key){
    typedef std::pair<TreeNode*,TreeNode*> Res;

    // end()
    if (node == &data.header)
    {
        if (data.size > 0
//            && data.header.right
//            && data.header.right->color==Black
            && m_keyMetaType.compare(data.header.right->data(m_offset1), key)<0)
            return Res(0, data.header.right);
        else
            return getInsertUniquePos(data, key);
    }
    else if (m_keyMetaType.compare(key, node->data(m_offset1))<0)
    {
        // First, try before...
        node_iterator before = node;
        if (node == data.header.left) // begin()
            return Res(data.header.left, data.header.left);
        else if (m_keyMetaType.compare((--before)->data(m_offset1), key)<0)
        {
            if (!before->right)
                return Res(nullptr, before.data());
            else
                return Res(node, node);
        }
        else
            return getInsertUniquePos(data, key);
    }
    else if (m_keyMetaType.compare(node->data(m_offset1), key)<0)
    {
        // ... then try after.
        node_iterator after = node;
        if (node == data.header.right)
            return Res(0, data.header.right);
        else if (m_keyMetaType.compare(key, (++after)->data(m_offset1))<0)
        {
            if (!node->right)
                return Res(0, node);
            else
                return Res(after.data(), after.data());
        }
        else
            return getInsertUniquePos(data, key);
    }
    else{
        // Equivalent keys.
        return Res(node, 0);
    }
}


std::pair<AutoMapAccess::TreeNode*, AutoMapAccess::TreeNode*> AutoMapAccess::getInsertEqualPos(MapData& data, const void* key){
    typedef std::pair<TreeNode*,TreeNode*> Res;
    TreeNode* node(data.header.left);
    TreeNode* node2(&data.header);
    while (node && node!=&data.header){
        node2 = node;
        node = m_keyMetaType.compare(key, node->data(m_offset1))<0 ?
                   node->left : node->right;
    }
    return Res(node, node2);
}

std::pair<AutoMapAccess::TreeNode*, AutoMapAccess::TreeNode*> AutoMapAccess::getInsertHintEqualPos(MapData& data, TreeNode* node, const void* key){
    typedef std::pair<TreeNode*,TreeNode*> Res;
    // end()
    if (node == &data.header)
    {
        if (data.size > 0
            && !(m_keyMetaType.compare(key, data.header.right->data(m_offset1))<0))
            return Res(nullptr, data.header.right);
        else
            return getInsertEqualPos(data, key);
    }
    else if (!(m_keyMetaType.compare(node->data(m_offset1), key)<0))
    {
        // First, try before...
        node_iterator before(node);
        if (node == data.header.left) // begin()
            return Res(data.header.left, data.header.left);
        else if (!(m_keyMetaType.compare(key, (--before)->data(m_offset1))<0))
        {
            if (!before->right)
                return Res(nullptr, before.data());
            else
                return Res(node, node);
        }
        else
            return getInsertEqualPos(data, key);
    }
    else
    {
        // ... then try after.
        node_iterator after(node);
        if (node == data.header.right)
            return Res(nullptr, data.header.right);
        else if (!(m_keyMetaType.compare((++after)->data(m_offset1), key)<0))
        {
            if (!node->right)
                return Res(nullptr, node);
            else
                return Res(after.data(), after.data());
        }
        else
            return Res(nullptr, nullptr);
    }
}

#endif

AutoMapAccess::TreeNode* AutoMapAccess::erase(MapData& data, node_iterator first, node_iterator last){
    const node_iterator _begin = begin(data);
    if (first == _begin
#if defined(Q_CC_MSVC)
        && last->isNil
#else
        && last == end(data)
#endif
        ) {
        // erase all
        clear(data);
        return &*last;
    }

    // partial erase, one at a time
    while (first != last) {
        erase(data, first++);
    }
    return &*last;
}

AutoMapAccess::node_iterator AutoMapAccess::erase(MapData& data, node_iterator iter){
    node_iterator successor = iter;
    ++successor;
    TreeNode* _Erasednode = extract(data, iter); // node to erase
#if defined(Q_CC_MSVC)
    orphanPtr(data, _Erasednode);
#endif
    destroy(_Erasednode);
    return successor;
}

QPair<AutoMapAccess::TreeNode*,AutoMapAccess::TreeNode*> AutoMapAccess::eqrange(const MapData& data, const void* key){
#if defined(Q_CC_MSVC)
    TreeNode* pnode   = data.head->parent;
    TreeNode* lonode  = data.head;
    TreeNode* hinode  = data.head;

    while (!pnode->isNil) {
        const void* nodekey = pnode->data(m_offset1);
        if (m_keyMetaType.compare(nodekey, key)<0) {
            pnode = pnode->right;
        } else {
            if (hinode->isNil && m_keyMetaType.compare(key, nodekey)>0) {
                hinode = pnode;
            }

            lonode = pnode;
            pnode  = pnode->left;
        }
    }

    pnode = hinode->isNil ? data.head->parent : hinode->left; // continue scan for upper bound
    while (!pnode->isNil) {
        const void* nodekey = pnode->data(m_offset1);
        auto cmp = m_keyMetaType.compare(key, nodekey);
        if (cmp<0) {
            hinode = pnode;
            pnode  = pnode->left;
        } else {
            pnode = pnode->right;
        }
    }

    return {lonode, hinode};
#elif defined(_LIBCPP_VERSION)
    TreeNode* __result = reinterpret_cast<TreeNode*>(&data.header);
    TreeNode* __rt = data.header.left;
    while (__rt != nullptr)
    {
        const void* nodekey = __rt->data(m_offset1);
        auto cmp = m_keyMetaType.compare(key, nodekey);
        if (cmp<0)
        {
            __result = __rt;
            __rt = __rt->left;
        }
        else if (cmp>0)
            __rt = __rt->right;
        else{
            node_iterator next(__rt);
            node_iterator _end(end(data));
            do{
                ++next;
                if(_end==next)
                    break;
                nodekey = next->data(m_offset1);
            }while(m_keyMetaType.equals(nodekey, key));

            node_iterator bgn(begin(data));
            node_iterator prev(__rt);
            do{
                __rt = prev.data();
                if(bgn==prev)
                    break;
                --prev;
                nodekey = prev->data(m_offset1);
            }while(m_keyMetaType.equals(nodekey, key));

            return {__rt, next.data()};
        }
    }
    return {__result, __result};
#elif defined(__GLIBCXX__)
    TreeNode* pnode = data.header.parent;
    TreeNode* lonode = &data.header;
    while (pnode)
    {
        const void* nodekey = pnode->data(m_offset1);
        auto cmp = m_keyMetaType.compare(nodekey, key);
        if (cmp<0) {
            pnode = pnode->right;
        } else if (cmp>0) {
            lonode = pnode;
            pnode  = pnode->left;
        } else {
            node_iterator next(pnode);
            node_iterator end(&data.header);
            do{
                ++next;
                if(end==next)
                    break;
                nodekey = next->data(m_offset1);
            }while(m_keyMetaType.equals(nodekey, key));

            node_iterator begin(data.header.left);
            node_iterator prev(pnode);
            do{
                pnode = prev.data();
                if(begin==prev)
                    break;
                --prev;
                nodekey = prev->data(m_offset1);
            }while(m_keyMetaType.equals(nodekey, key));

            return {pnode, next.data()};
        }
    }
    return {lonode, lonode};
#endif
}

AutoMapAccess::node_iterator AutoMapAccess::find(const MapData& data, const void* key){
    TreeNode* found = findLowerBound(data, key);
    if (found
#if defined(Q_CC_MSVC)
            && !found->isNil
#else
            && found!=end(data).data()
#endif
        && m_keyMetaType.equals(found->data(m_offset1), key)) {
        return found;
    }
    return end(data);
}

#if defined(Q_CC_MSVC)
AutoMapAccess::TreeFindResult AutoMapAccess::findLowerBound(const MapData& data, const void* key){
    TreeFindResult result{{data.head->parent, TreeChild::Right}, data.head};
    TreeNode* trynode = data.head->parent;
    while (trynode && !trynode->isNil) {
        result.location.parent = trynode;
        const void* trykey = trynode->data(m_offset1);
        auto cmp = m_keyMetaType.compare(trykey, key);
        if (cmp<0) {
            result.location.child = TreeChild::Right;
            trynode = trynode->right;
        } else{
            result.location.child = TreeChild::Left;
            result.bound = trynode;
            trynode = trynode->left;
        }
    }
    return result;
}

AutoMapAccess::TreeNode* AutoMapAccess::findUpperBound(const MapData& data, const void* key){
    TreeFindResult result{{data.head->parent, TreeChild::Right}, data.head};
    TreeNode* trynode = data.head->parent;
    while (trynode && !trynode->isNil) {
        result.location.parent = trynode;
        const void* trykey = trynode->data(m_offset1);
        auto cmp = m_keyMetaType.compare(key, trykey);
        if (cmp<0) {
            result.location.child = TreeChild::Left;
            result.bound = trynode;
            trynode = trynode->left;
        } else{
            result.location.child = TreeChild::Right;
            trynode = trynode->right;
        }
    }
    return result;
}

AutoMapAccess::TreeNode* AutoMapAccess::insertNode(MapData& data, Location location, TreeNode* newNode){
    ++data.size;
    const auto head  = data.head;
    newNode->parent = location.parent;
    if (location.parent == head) { // first node in tree, just set head values
        head->left     = newNode;
        head->parent   = newNode;
        head->right    = newNode;
        newNode->color = Black; // the root is black
        return newNode;
    }

    if (location.child == TreeChild::Right) { // add to right of loc.parent
        location.parent->right = newNode;
        if (location.parent == head->right) { // remember rightmost node
            head->right = newNode;
        }
    } else { // add to left of loc.parent
        location.parent->left = newNode;
        if (location.parent == head->left) { // remember leftmost node
            head->left = newNode;
        }
    }

    for (TreeNode* pnode = newNode; pnode->parent->color == Red;) {
        if (pnode->parent == pnode->parent->parent->left) { // fixup red-red in left subtree
            const auto parent_sibling = pnode->parent->parent->right;
            if (parent_sibling->color == Red) { // parent's sibling has two red children, blacken both
                pnode->parent->color          = Black;
                parent_sibling->color          = Black;
                pnode->parent->parent->color = Red;
                pnode                           = pnode->parent->parent;
            } else { // parent's sibling has red and black children
                if (pnode == pnode->parent->right) { // rotate right child to left
                    pnode = pnode->parent;
                    rotateLeft(data, pnode);
                }

                pnode->parent->color          = Black; // propagate red up
                pnode->parent->parent->color = Red;
                rotateRight(data, pnode->parent->parent);
            }
        } else { // fixup red-red in right subtree
            const auto parent_sibling = pnode->parent->parent->left;
            if (parent_sibling->color == Red) { // parent's sibling has two red children, blacken both
                pnode->parent->color          = Black;
                parent_sibling->color          = Black;
                pnode->parent->parent->color = Red;
                pnode                           = pnode->parent->parent;
            } else { // parent's sibling has red and black children
                if (pnode == pnode->parent->left) { // rotate left child to right
                    pnode = pnode->parent;
                    rotateRight(data, pnode);
                }

                pnode->parent->color          = Black; // propagate red up
                pnode->parent->parent->color = Red;
                rotateLeft(data, pnode->parent->parent);
            }
        }
    }

    head->parent->color = Black; // root is always black
    return newNode;
}
#else
AutoMapAccess::TreeNode* AutoMapAccess::findLowerBound(const MapData& data, const void* key){
#if defined(_LIBCPP_VERSION)
    TreeNode* __result = reinterpret_cast<AutoMapAccess::TreeNode*>(&data.header);
    TreeNode* __root = data.header.left;
#elif defined(__GLIBCXX__)
    TreeNode* __result = &data.header;
    TreeNode* __root = data.header.parent;
#endif
    while (__root && __root!=&data.header)
    {
        const void* trykey = __root->data(m_offset1);
        auto cmp = m_keyMetaType.compare(trykey, key);
        if(cmp<0){
            __root = __root->right;
        }else{
            __result = __root;
            __root = __root->left;
        }
    }
    return __result;
}

AutoMapAccess::TreeNode* AutoMapAccess::findUpperBound(const MapData& data, const void* key){
#if defined(_LIBCPP_VERSION)
    TreeNode* __result = reinterpret_cast<AutoMapAccess::TreeNode*>(&data.header);
    TreeNode* __root = data.header.left;
#elif defined(__GLIBCXX__)
    TreeNode* __result = &data.header;
    TreeNode* __root = data.header.parent;
#endif
    while (__root && __root!=&data.header){
        const void* trykey = __root->data(m_offset1);
        auto cmp = m_keyMetaType.compare(key, trykey);
        if (cmp<0) {
            __result = __root;
            __root = __root->left;
        } else{
            __root = __root->right;
        }
    }
    return __result;
}
#endif

void AutoMapAccess::copyNode(QList<TreeNode*>& nextNodes, QHash<TreeNode*,TreeNode*> &nodesMap, TreeNode* node){
    if(node && !nodesMap.contains(node)){
        TreeNode* newNode;
        if (m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            newNode = new(operator new(m_size, std::align_val_t(m_align))) TreeNode();
        else
            newNode = new(operator new(m_size)) TreeNode();
#if defined(Q_CC_MSVC)
        if(!node->isNil){
#endif
            m_keyMetaType.construct(newNode->data(m_offset1), node->data(m_offset1));
            m_valueMetaType.construct(newNode->data(m_offset2), node->data(m_offset2));
#if defined(Q_CC_MSVC)
        }
        newNode->isNil = node->isNil;
#endif
        newNode->color = node->color;
        nodesMap[node] = newNode;
        nextNodes << node->left;
#if !defined(_LIBCPP_VERSION)
        nextNodes << node->parent;
#endif
        nextNodes << node->right;
    }
};

AutoMapAccess::MapData& AutoMapAccess::detach(MapDataPointer& d){
    if(!d){
        MapData* mapData = createMapData();
        d.reset(mapData);
    } else if (d->ref.loadRelaxed() != 1) {
        QList<TreeNode*> nextNodes;
        QHash<TreeNode*,TreeNode*> nodesMap;
        MapData* mapData = createMapData();
        mapData->size = d->size;
#if defined(Q_CC_MSVC)
        nodesMap[d->head] = mapData->head;
        nextNodes << d->head->left;
        nextNodes << d->head->parent;
        nextNodes << d->head->right;
#elif defined(_LIBCPP_VERSION)
        nodesMap[reinterpret_cast<TreeNode*>(&d->header)] = reinterpret_cast<TreeNode*>(&mapData->header);
        nextNodes << d->header.left;
        nextNodes << d->begin;
#elif defined(__GLIBCXX__)
        nodesMap[&d->header] = &mapData->header;
        nextNodes << d->header.left;
        nextNodes << d->header.parent;
        nextNodes << d->header.right;
#endif
        while(!nextNodes.isEmpty()){
            QList<TreeNode*> copy;
            nextNodes.swap(copy);
            while(!copy.isEmpty()){
                copyNode(nextNodes, nodesMap, copy.takeLast());
            }
        }
        QHash<TreeNode*,TreeNode*> nodesMap2 = nodesMap;
#if defined(_LIBCPP_VERSION)
        nodesMap2.take(reinterpret_cast<TreeNode*>(&d->header));
#elif defined(__GLIBCXX__)
        nodesMap2.take(&d->header);
#endif
        nodesMap2.take(nullptr);
        for(auto iter = nodesMap2.constKeyValueBegin(); iter!=nodesMap2.constKeyValueEnd(); ++iter){
            iter->second->left = nodesMap[iter->first->left];
#if defined(_LIBCPP_VERSION)
            iter->second->parent = nodesMap[reinterpret_cast<TreeNode*>(iter->first->parent)];
#elif defined(Q_CC_MSVC) || defined(__GLIBCXX__)
            iter->second->parent = nodesMap[iter->first->parent];
#endif
            iter->second->right = nodesMap[iter->first->right];
        }
#if defined(Q_CC_MSVC)
#elif defined(_LIBCPP_VERSION)
        mapData->begin = nodesMap[d->begin];
        mapData->header.left = nodesMap[d->header.left];
#elif defined(__GLIBCXX__)
        mapData->header.left = nodesMap[d->header.left];
        mapData->header.parent = nodesMap[d->header.parent];
        mapData->header.right = nodesMap[d->header.right];
#endif
        d.reset(mapData);
    }
    return *d;
}

AutoMapAccess::MapData* AutoMapAccess::createMapData(){
    MapData *newData = new MapData;
#if defined(Q_CC_MSVC)
#if _ITERATOR_DEBUG_LEVEL == 2
    std::allocator<std::_Container_proxy> _Alproxy;
    std::_Container_proxy_ptr<std::allocator<std::_Container_proxy>> _Proxy(_Alproxy, *newData);
#endif
    TreeNode* node;
    if (m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
        node = new(operator new(m_size, std::align_val_t(m_align))) TreeNode();
    else
        node = new(operator new(m_size)) TreeNode();
    node->left = node;
    node->parent = node;
    node->right = node;
    node->color = Black;
    node->isNil = true;
    newData->head = node;
#if _ITERATOR_DEBUG_LEVEL == 2
    _Proxy._Release();
#endif
#elif defined(_LIBCPP_VERSION)
    newData->begin = reinterpret_cast<TreeNode*>(&newData->header);
#elif defined(__GLIBCXX__)
    newData->header.left = &newData->header;
    newData->header.parent = nullptr;
    newData->header.right = &newData->header;
    newData->header.color = Red;
#endif
    return newData;
}

#if defined(_LIBCPP_VERSION)
AutoMapAccess::TreeNode* AutoMapAccess::MapData::end(){
    return reinterpret_cast<AutoMapAccess::TreeNode*>(&header);
}
#endif

AutoMapAccess::node_iterator AutoMapAccess::end(const MapData& data){
#if defined(Q_CC_MSVC)
    return data.head;
#elif defined(_LIBCPP_VERSION)
    return reinterpret_cast<AutoMapAccess::TreeNode*>(&data.header);
#elif defined(__GLIBCXX__)
    return &data.header;
#endif
}

AutoMapAccess::node_iterator AutoMapAccess::begin(const MapData& data){
#if defined(Q_CC_MSVC)
    return data.head->left;
#elif defined(_LIBCPP_VERSION)
    return data.begin;
#elif defined(__GLIBCXX__)
    return data.header.left;
#endif
}

void AutoMapAccess::insertOrAssign(MapData& data, const void* key, const void* value){
#if defined(Q_CC_MSVC)
    TreeFindResult loc = findLowerBound(data, key);
    if (!isMulti() && loc.bound && !loc.bound->isNil && m_keyMetaType.equals(loc.bound->data(m_offset1), key)) {
        m_valueMetaType.destruct(loc.bound->data(m_offset2));
        m_valueMetaType.construct(loc.bound->data(m_offset2), value);
    }else{
        TreeNode* newNode;
        if (m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            newNode = new(operator new(m_size, std::align_val_t(m_align))) TreeNode();
        else
            newNode = new(operator new(m_size)) TreeNode();
        newNode->left = data.head;
        newNode->parent = data.head;
        newNode->right = data.head;
        newNode->color = Red;
        newNode->isNil = false;
        m_keyMetaType.construct(newNode->data(m_offset1), key);
        m_valueMetaType.construct(newNode->data(m_offset2), value);
        insertNode(data, loc.location, newNode);
    }
#else
    TreeNode* lowerBound = findLowerBound(data, key);
    if (!isMulti() && lowerBound && lowerBound!=end(data).data() && m_keyMetaType.equals(lowerBound->data(m_offset1), key)) {
        m_valueMetaType.destruct(lowerBound->data(m_offset2));
        m_valueMetaType.construct(lowerBound->data(m_offset2), value);
    }else{
#if defined(_LIBCPP_VERSION)
        TreeEndNode* __parent{nullptr};
        TreeNode* __dummy{nullptr};
        TreeNode*& __child = isMulti() ? findLeaf(data, lowerBound, __parent, key) : findEqualHint(data, lowerBound, __parent, __dummy, key);
        if(__child==nullptr || isMulti()){
            TreeNode* newNode;
            if (m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
                newNode = new(operator new(m_size, std::align_val_t(m_align))) TreeNode();
            else
                newNode = new(operator new(m_size)) TreeNode();
            newNode->left = nullptr;
            newNode->right = nullptr;
            newNode->parent = __parent;
            m_keyMetaType.construct(newNode->data(m_offset1), key);
            m_valueMetaType.construct(newNode->data(m_offset2), value);
            __child = newNode;
            if (data.begin->left != nullptr)
                data.begin = data.begin->left;
            std::__tree_balance_after_insert(reinterpret_cast<std::__tree_node_base<void*>*>(data.header.left), reinterpret_cast<std::__tree_node_base<void*>*>(__child));
            ++data.size;
        }
#elif defined(__GLIBCXX__)
        TreeNode* newNode;
        if (m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            newNode = new(operator new(m_size, std::align_val_t(m_align))) TreeNode();
        else
            newNode = new(operator new(m_size)) TreeNode();
        newNode->left = nullptr;
        newNode->parent = nullptr;
        newNode->right = nullptr;
        m_keyMetaType.construct(newNode->data(m_offset1), key);
        m_valueMetaType.construct(newNode->data(m_offset2), value);
        std::pair<TreeNode*,TreeNode*> res = isMulti() ? getInsertHintEqualPos(data, lowerBound, key) : getInsertHintUniquePos(data, lowerBound, key);
        ++data.size;
        TreeNode* header = &data.header;
        bool insert_left = (res.first || res.second == header
                            || m_keyMetaType.compare(res.second->data(m_offset1), key)>=0);
        std::_Rb_tree_insert_and_rebalance(insert_left,
                                           reinterpret_cast<std::_Rb_tree_node_base*>(newNode),
                                           reinterpret_cast<std::_Rb_tree_node_base*>(res.second),
                                           *reinterpret_cast<std::_Rb_tree_node_base*>(header));
#endif
    }
#endif
}

void AutoMapAccess::insertOrAssign(MapData& data, const void* key, JNIEnv *env, jobject value){
#if defined(Q_CC_MSVC)
    TreeFindResult loc = findLowerBound(data, key);
    if (!isMulti() && loc.bound && !loc.bound->isNil && m_keyMetaType.equals(loc.bound->data(m_offset1), key)) {
        jvalue jv;
        jv.l = value;
        void* target = loc.bound->data(m_offset2);
        m_valueExternalToInternalConverter(env, nullptr, jv, target, jValueType::l);
    }else{
        TreeNode* newNode;
        if (m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            newNode = new(operator new(m_size, std::align_val_t(m_align))) TreeNode();
        else
            newNode = new(operator new(m_size)) TreeNode();
        newNode->left = data.head;
        newNode->parent = data.head;
        newNode->right = data.head;
        newNode->color = Red;
        newNode->isNil = false;
        m_keyMetaType.construct(newNode->data(m_offset1), key);
        void* target = newNode->data(m_offset2);
        m_valueMetaType.construct(target);
        jvalue jv;
        jv.l = value;
        m_valueExternalToInternalConverter(env, nullptr, jv, target, jValueType::l);
        insertNode(data, loc.location, newNode);
    }
#else
    TreeNode* lowerBound = findLowerBound(data, key);
    if (!isMulti() && lowerBound && lowerBound!=end(data).data() && m_keyMetaType.equals(lowerBound->data(m_offset1), key)) {
        jvalue jv;
        jv.l = value;
        void* target = lowerBound->data(m_offset2);
        m_valueExternalToInternalConverter(env, nullptr, jv, target, jValueType::l);
    }else{
#if defined(_LIBCPP_VERSION)
        TreeEndNode* __parent{nullptr};
        TreeNode* __dummy{nullptr};
        TreeNode*& __child = isMulti() ? findLeaf(data, lowerBound, __parent, key) : findEqualHint(data, lowerBound, __parent, __dummy, key);
        if(__child==nullptr || isMulti()){
            TreeNode* newNode;
            if (m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
                newNode = new(operator new(m_size, std::align_val_t(m_align))) TreeNode();
            else
                newNode = new(operator new(m_size)) TreeNode();
            newNode->left = nullptr;
            newNode->right = nullptr;
            newNode->parent = __parent;
            m_keyMetaType.construct(newNode->data(m_offset1), key);
            void* target = newNode->data(m_offset2);
            m_valueMetaType.construct(target);
            jvalue jv;
            jv.l = value;
            m_valueExternalToInternalConverter(env, nullptr, jv, target, jValueType::l);
            __child = newNode;
            if (data.begin->left != nullptr)
                data.begin = data.begin->left;
            std::__tree_balance_after_insert(reinterpret_cast<std::__tree_node_base<void*>*>(data.header.left), reinterpret_cast<std::__tree_node_base<void*>*>(__child));
            ++data.size;
        }
#elif defined(__GLIBCXX__)
        TreeNode* newNode;
        if (m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            newNode = new(operator new(m_size, std::align_val_t(m_align))) TreeNode();
        else
            newNode = new(operator new(m_size)) TreeNode();
        newNode->left = nullptr;
        newNode->parent = nullptr;
        newNode->right = nullptr;
        m_keyMetaType.construct(newNode->data(m_offset1), key);
        void* target = newNode->data(m_offset2);
        m_valueMetaType.construct(target);
        jvalue jv;
        jv.l = value;
        m_valueExternalToInternalConverter(env, nullptr, jv, target, jValueType::l);
        std::pair<TreeNode*,TreeNode*> res = isMulti() ? getInsertHintEqualPos(data, lowerBound, key) : getInsertHintUniquePos(data, lowerBound, key);
        ++data.size;
        TreeNode* header = &data.header;
        bool insert_left = (res.first || res.second == header
                            || m_keyMetaType.compare(res.second->data(m_offset1), key)>=0);
        std::_Rb_tree_insert_and_rebalance(insert_left,
                                           reinterpret_cast<std::_Rb_tree_node_base*>(newNode),
                                           reinterpret_cast<std::_Rb_tree_node_base*>(res.second),
                                           *reinterpret_cast<std::_Rb_tree_node_base*>(header));
#endif
    }
#endif
}

// Both functions copy backwards: in a multi map insertOrAssign puts a new element in front of the elements
// with an equal key, so copying from the last to the first element keeps the order of copyFrom.
qsizetype AutoMapAccess::copyIfNotEquivalentTo(MapData& data, const MapData& copyFrom, const void* key){
    qsizetype result = 0;
    node_iterator cbegin(begin(copyFrom));
    node_iterator iter(end(copyFrom));
    while(iter != cbegin){
        --iter;
        const void* theirKey = iter->data(m_offset1);
        if (m_keyMetaType.equals(key, theirKey)) {
            ++result;
        }else{
            const void* theirValue = iter->data(m_offset2);
            insertOrAssign(data, theirKey, theirValue);
        }
    }
    return result;
}

qsizetype AutoMapAccess::copyIfNotEquivalentTo(MapData& data, const MapData& copyFrom, const void* key, const void* value){
    qsizetype result = 0;
    node_iterator cbegin(begin(copyFrom));
    node_iterator iter(end(copyFrom));
    while(iter != cbegin){
        --iter;
        const void* theirKey = iter->data(m_offset1);
        const void* theirValue = iter->data(m_offset2);
        if (m_keyMetaType.equals(key, theirKey) && m_valueMetaType.equals(value, theirValue)) {
            ++result;
        }else{
            insertOrAssign(data, theirKey, theirValue);
        }
    }
    return result;
}

void AutoMapAccess::clear(MapData& data){
#if defined(Q_CC_MSVC)
    orphanPtr(data, nullptr);
    auto _Head = data.head;
    eraseTree(data, _Head->parent);
    _Head->parent  = _Head;
    _Head->left    = _Head;
    _Head->right   = _Head;
#elif defined(_LIBCPP_VERSION)
    eraseTree(data, data.header.left);
    data.begin = reinterpret_cast<TreeNode*>(&data.header);
    data.header.left = nullptr;
#elif defined(__GLIBCXX__)
    eraseTree(data, data.header.parent);
    data.header.parent = nullptr;
    data.header.left = &data.header;
    data.header.right = &data.header;
#endif
    data.size = 0;
}

AutoMapAccess::AutoMapAccess(const AutoMapAccess & other)
    :AbstractMapAccess(), AbstractNestedAssociativeAccess(),
      m_keyMetaType(other.m_keyMetaType),
      m_keyHashFunction(other.m_keyHashFunction),
      m_keyInternalToExternalConverter(other.m_keyInternalToExternalConverter),
      m_keyExternalToInternalConverter(other.m_keyExternalToInternalConverter),
      m_keyNestedContainerAccess(other.m_keyNestedContainerAccess),
      m_valueMetaType(other.m_valueMetaType),
      m_valueHashFunction(other.m_valueHashFunction),
      m_valueInternalToExternalConverter(other.m_valueInternalToExternalConverter),
      m_valueExternalToInternalConverter(other.m_valueExternalToInternalConverter),
      m_valueNestedContainerAccess(other.m_valueNestedContainerAccess),
      m_align(other.m_align),
      m_offset1(other.m_offset1),
      m_offset2(other.m_offset2),
      m_size(other.m_size),
      m_keyOwnerFunction(other.m_keyOwnerFunction),
      m_valueOwnerFunction(other.m_valueOwnerFunction),
      m_keyDataType(other.m_keyDataType),
      m_valueDataType(other.m_valueDataType)
{
}

AutoMapAccess::~AutoMapAccess(){}

std::unique_ptr<AbstractMapAccess::KeyValueIterator> AutoMapAccess::keyValueIterator(const void* container) {
    class KeyValueIterator : public AbstractMapAccess::KeyValueIterator{
        AutoMapAccess* m_access;
        node_iterator current;
        node_iterator end;
    public:
        KeyValueIterator(AutoMapAccess* _access, const MapDataPointer& d)
            :m_access(_access), current(d ? _access->begin(*d) : node_iterator{}), end(d? _access->end(*d) : node_iterator{}){}
    protected:
        AbstractAssociativeAccess* access() override {return m_access;}
    private:
        KeyValueIterator(const KeyValueIterator& other)
            :m_access(other.m_access),
            current(other.current),
            end(other.end) {}
    public:
        bool hasNext() override{
            return current!=end;
        }
        QPair<jobject,jobject> next(JNIEnv * env) override{
            jvalue k;
            k.l = nullptr;
            jvalue v;
            v.l = nullptr;
            m_access->m_keyInternalToExternalConverter(env, nullptr, current->data(m_access->m_offset1), k, true);
            m_access->m_valueInternalToExternalConverter(env, nullptr, current->data(m_access->m_offset2), v, true);
            ++current;
            return {k.l, v.l};
        }
        QPair<const void*,const void*> next() override {
            void* key = current->data(m_access->m_offset1);
            void* value = current->data(m_access->m_offset2);
            ++current;
            if(m_access->m_keyDataType & AbstractContainerAccess::PointersMask){
                key = *reinterpret_cast<void**>(key);
            }
            if(m_access->m_valueDataType & AbstractContainerAccess::PointersMask){
                value = *reinterpret_cast<void**>(value);
            }
            return {key, value};
        }
        bool operator==(const AbstractMapAccess::KeyValueIterator& other) const override {
            return current==reinterpret_cast<const KeyValueIterator&>(other).current;
        }
        std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator> clone() const override {
            return std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator>(new KeyValueIterator(*this));
        }
        bool isConst() override{
            return true;
        }
        QPair<const void*,const void*> constNext() override {
            void* key = current->data(m_access->m_offset1);
            void* value = current->data(m_access->m_offset2);
            ++current;
            return {key, value};
        }
        QPair<const void*,void*> mutableNext() override {
            return {nullptr, nullptr};
        }
        std::function<jobject(JNIEnv*,const void*)> keyConverter() const override {
            if(m_access->m_keyDataType & AbstractContainerAccess::PointersMask){
                return [internalToExternalConverter = m_access->m_keyInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, &pointer, _value, true);
                    return _value.l;
                };
            }else if (JObjectValueWrapper::isValueType(m_access->m_keyMetaType)
                       || isNativeWrapperMetaType(m_access->m_keyMetaType)
                       || isJObjectWrappedMetaType(m_access->m_keyMetaType)) {
                return [](JNIEnv* env,const void* pointer) -> jobject{
                    return reinterpret_cast<const JObjectWrapper*>(pointer)->object(env);
                };
            }else{
                return [internalToExternalConverter = m_access->m_keyInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, pointer, _value, true);
                    return _value.l;
                };
            }
        }
        std::function<jobject(JNIEnv*,const void*)> valueConverter() const override {
            if(m_access->m_valueDataType & AbstractContainerAccess::PointersMask){
                return [internalToExternalConverter = m_access->m_valueInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, &pointer, _value, true);
                    return _value.l;
                };
            }else if (JObjectValueWrapper::isValueType(m_access->m_valueMetaType)
                       || isNativeWrapperMetaType(m_access->m_valueMetaType)
                       || isJObjectWrappedMetaType(m_access->m_valueMetaType)) {
                return [](JNIEnv* env,const void* pointer) -> jobject{
                    return reinterpret_cast<const JObjectWrapper*>(pointer)->object(env);
                };
            }else{
                return [internalToExternalConverter = m_access->m_valueInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, pointer, _value, true);
                    return _value.l;
                };
            }
        }
    };
    return std::unique_ptr<AbstractMapAccess::KeyValueIterator>(new KeyValueIterator(this, *reinterpret_cast<const MapDataPointer*>(container)));
}

std::unique_ptr<AbstractMapAccess::KeyValueIterator> AutoMapAccess::keyValueIterator(void* container) {
    class KeyValueIterator : public AbstractMapAccess::KeyValueIterator{
        AutoMapAccess* m_access;
        node_iterator current;
        node_iterator end;
    public:
        KeyValueIterator(AutoMapAccess* _access, MapDataPointer& d)
            :m_access(_access), current(d ? _access->begin(*d) : node_iterator{}), end(d? _access->end(*d) : node_iterator{}){}
    protected:
        AbstractAssociativeAccess* access() override {return m_access;}
    private:
        KeyValueIterator(const KeyValueIterator& other)
            :m_access(other.m_access),
            current(other.current),
            end(other.end) {}
    public:
        bool hasNext() override{
            return current!=end;
        }
        QPair<jobject,jobject> next(JNIEnv * env) override{
            jvalue k;
            k.l = nullptr;
            jvalue v;
            v.l = nullptr;
            m_access->m_keyInternalToExternalConverter(env, nullptr, current->data(m_access->m_offset1), k, true);
            m_access->m_valueInternalToExternalConverter(env, nullptr, current->data(m_access->m_offset2), v, true);
            ++current;
            return {k.l, v.l};
        }
        QPair<const void*,const void*> next() override {
            void* key = current->data(m_access->m_offset1);
            void* value = current->data(m_access->m_offset2);
            ++current;
            if(m_access->m_keyDataType & AbstractContainerAccess::PointersMask){
                key = *reinterpret_cast<void**>(key);
            }
            if(m_access->m_valueDataType & AbstractContainerAccess::PointersMask){
                value = *reinterpret_cast<void**>(value);
            }
            return {key, value};
        }
        bool operator==(const AbstractMapAccess::KeyValueIterator& other) const override {
            return current==reinterpret_cast<const KeyValueIterator&>(other).current;
        }
        std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator> clone() const override {
            return std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator>(new KeyValueIterator(*this));
        }
        bool isConst() override{
            return false;
        }
        QPair<const void*,const void*> constNext() override {
            void* key = current->data(m_access->m_offset1);
            void* value = current->data(m_access->m_offset2);
            ++current;
            return {key, value};
        }
        QPair<const void*,void*> mutableNext() override {
            void* key = current->data(m_access->m_offset1);
            void* value = current->data(m_access->m_offset2);
            ++current;
            return {key, value};
        }
        std::function<jobject(JNIEnv*,const void*)> keyConverter() const override {
            if(m_access->m_keyDataType & AbstractContainerAccess::PointersMask){
                return [internalToExternalConverter = m_access->m_keyInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, &pointer, _value, true);
                    return _value.l;
                };
            }else if (JObjectValueWrapper::isValueType(m_access->m_keyMetaType)
                       || isNativeWrapperMetaType(m_access->m_keyMetaType)
                       || isJObjectWrappedMetaType(m_access->m_keyMetaType)) {
                return [](JNIEnv* env,const void* pointer) -> jobject{
                    return reinterpret_cast<const JObjectWrapper*>(pointer)->object(env);
                };
            }else{
                return [internalToExternalConverter = m_access->m_keyInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, pointer, _value, true);
                    return _value.l;
                };
            }
        }
        std::function<jobject(JNIEnv*,const void*)> valueConverter() const override {
            if(m_access->m_valueDataType & AbstractContainerAccess::PointersMask){
                return [internalToExternalConverter = m_access->m_valueInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, &pointer, _value, true);
                    return _value.l;
                };
            }else if (JObjectValueWrapper::isValueType(m_access->m_valueMetaType)
                       || isNativeWrapperMetaType(m_access->m_valueMetaType)
                       || isJObjectWrappedMetaType(m_access->m_valueMetaType)) {
                return [](JNIEnv* env,const void* pointer) -> jobject{
                    return reinterpret_cast<const JObjectWrapper*>(pointer)->object(env);
                };
            }else{
                return [internalToExternalConverter = m_access->m_valueInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, pointer, _value, true);
                    return _value.l;
                };
            }
        }
    };
    return std::unique_ptr<AbstractMapAccess::KeyValueIterator>(new KeyValueIterator(this, *reinterpret_cast<MapDataPointer*>(container)));
}

AutoMapAccess::AutoMapAccess(
                const QMetaType& keyMetaType,
                const QtJambiUtils::QHashFunction& keyHashFunction,
                const QtJambiUtils::InternalToExternalConverter& keyInternalToExternalConverter,
                const QtJambiUtils::ExternalToInternalConverter& keyExternalToInternalConverter,
                const QSharedPointer<AbstractContainerAccess>& keyNestedContainerAccess,
                PtrOwnerFunction keyOwnerFunction,
                AbstractContainerAccess::DataType keyDataType,
                const QMetaType& valueMetaType,
                const QtJambiUtils::QHashFunction& valueHashFunction,
                const QtJambiUtils::InternalToExternalConverter& valueInternalToExternalConverter,
                const QtJambiUtils::ExternalToInternalConverter& valueExternalToInternalConverter,
                const QSharedPointer<AbstractContainerAccess>& valueNestedContainerAccess,
                PtrOwnerFunction valueOwnerFunction,
                AbstractContainerAccess::DataType valueDataType
        )
    : AbstractMapAccess(), AbstractNestedAssociativeAccess(),
      m_keyMetaType(keyMetaType),
      m_keyHashFunction(keyHashFunction),
      m_keyInternalToExternalConverter(keyInternalToExternalConverter),
      m_keyExternalToInternalConverter(keyExternalToInternalConverter),
      m_keyNestedContainerAccess(keyNestedContainerAccess),
      m_valueMetaType(valueMetaType),
      m_valueHashFunction(valueHashFunction),
      m_valueInternalToExternalConverter(valueInternalToExternalConverter),
      m_valueExternalToInternalConverter(valueExternalToInternalConverter),
      m_valueNestedContainerAccess(valueNestedContainerAccess),
      m_align(qMax(m_keyMetaType.alignOf(), m_valueMetaType.alignOf())),
      m_offset1(0),
      m_offset2(0),
      m_size(0),
      m_keyOwnerFunction(keyOwnerFunction),
      m_valueOwnerFunction(valueOwnerFunction),
      m_keyDataType(keyDataType),
      m_valueDataType(valueDataType)
{
    Q_ASSERT(m_keyInternalToExternalConverter);
    Q_ASSERT(m_keyExternalToInternalConverter);
    Q_ASSERT(m_valueInternalToExternalConverter);
    Q_ASSERT(m_valueExternalToInternalConverter);
    Q_ASSERT(m_keyMetaType.id()!=QMetaType::UnknownType
            && m_keyMetaType.id()!=QMetaType::Void);
    Q_ASSERT(m_valueMetaType.id()!=QMetaType::UnknownType
            && m_valueMetaType.id()!=QMetaType::Void);
#if defined(Q_CC_MSVC)
    m_offset1 = qsizetype(&static_cast<TreeNode*>(0)->isNil) + sizeof(decltype(std::declval<TreeNode>().isNil));
#elif defined(_LIBCPP_VERSION)
    m_offset1 = qsizetype(&static_cast<TreeNode*>(0)->color) + sizeof(decltype(std::declval<TreeNode>().color));
#elif defined(__GLIBCXX__)
    m_offset1 = qsizetype(&static_cast<TreeNode*>(0)->right) + sizeof(decltype(std::declval<TreeNode>().right));
#endif
    auto pairAlign = qMax(m_valueMetaType.alignOf(), m_keyMetaType.alignOf());
    if(m_offset1%pairAlign>0)
        m_offset1 += pairAlign-m_offset1%pairAlign;
    m_offset2 = m_offset1 + m_keyMetaType.sizeOf();
    if(m_offset2%m_valueMetaType.alignOf()>0)
        m_offset2 += m_valueMetaType.alignOf()-m_offset2%m_valueMetaType.alignOf();
    m_size = m_offset2 + m_valueMetaType.sizeOf();
}

AbstractNestedAssociativeAccess* AutoMapAccess::asNested() { return this; }
void AutoMapAccess::dispose(){ delete this; }
AbstractMapAccess* AutoMapAccess::clone(){ return new AutoMapAccess(*this); }

const QMetaType& AutoMapAccess::keyMetaType(){
    return m_keyMetaType;
}

const QMetaType& AutoMapAccess::valueMetaType(){
    return m_valueMetaType;
}

AbstractContainerAccess::DataType AutoMapAccess::keyType() {return m_keyDataType;}
AbstractContainerAccess::DataType AutoMapAccess::valueType() {return m_valueDataType;}

AbstractContainerAccess* AutoMapAccess::keyNestedContainerAccess() {
    return m_keyNestedContainerAccess ? m_keyNestedContainerAccess->clone() : nullptr;
}

AbstractContainerAccess* AutoMapAccess::valueNestedContainerAccess() {
    return m_valueNestedContainerAccess ? m_valueNestedContainerAccess->clone() : nullptr;
}

const QSharedPointer<AbstractContainerAccess>& AutoMapAccess::sharedKeyNestedContainerAccess(){
    return m_keyNestedContainerAccess;
}
const QSharedPointer<AbstractContainerAccess>& AutoMapAccess::sharedValueNestedContainerAccess(){
    return m_valueNestedContainerAccess;
}
bool AutoMapAccess::hasKeyNestedContainerAccess() {
    return !m_keyNestedContainerAccess.isNull();
}
bool AutoMapAccess::hasKeyNestedPointers() {
    if(hasKeyNestedContainerAccess()){
        if(m_keyNestedContainerAccess->isSequential()){
            auto daccess = static_cast<AbstractSequentialAccess*>(m_keyNestedContainerAccess.data());
            return (daccess->elementType() & PointersMask) || daccess->hasNestedPointers();
        }else if(m_keyNestedContainerAccess->isAssociative()){
            auto daccess = static_cast<AbstractAssociativeAccess*>(m_keyNestedContainerAccess.data());
            return (daccess->keyType() & PointersMask) || daccess->hasKeyNestedPointers() || (daccess->valueType() & PointersMask) || daccess->hasValueNestedPointers();
        }else if(m_keyNestedContainerAccess->isPair()){
            auto daccess = static_cast<AbstractPairAccess*>(m_keyNestedContainerAccess.data());
            return (daccess->firstType() & PointersMask) || daccess->hasFirstNestedPointers() || (daccess->secondType() & PointersMask) || daccess->hasSecondNestedPointers();
        }
    }
    return false;
}
bool AutoMapAccess::hasValueNestedContainerAccess() {
    return !m_valueNestedContainerAccess.isNull();
}
bool AutoMapAccess::hasValueNestedPointers() {
    if(hasValueNestedContainerAccess()){
        if(m_valueNestedContainerAccess->isSequential()){
            auto daccess = static_cast<AbstractSequentialAccess*>(m_valueNestedContainerAccess.data());
            return (daccess->elementType() & PointersMask) || daccess->hasNestedPointers();
        }else if(m_valueNestedContainerAccess->isAssociative()){
            auto daccess = static_cast<AbstractAssociativeAccess*>(m_valueNestedContainerAccess.data());
            return (daccess->keyType() & PointersMask) || daccess->hasKeyNestedPointers() || (daccess->valueType() & PointersMask) || daccess->hasValueNestedPointers();
        }else if(m_valueNestedContainerAccess->isPair()){
            auto daccess = static_cast<AbstractPairAccess*>(m_valueNestedContainerAccess.data());
            return (daccess->firstType() & PointersMask) || daccess->hasFirstNestedPointers() || (daccess->secondType() & PointersMask) || daccess->hasSecondNestedPointers();
        }
    }
    return false;
}

const QObject* AutoMapAccess::getOwner(const void* container){
    if(hasOwnerFunction() && size(container)>0){
        auto iter = constKeyValueIterator(container);
        while(iter->hasNext()){
            auto current = iter->next();
            if(m_keyOwnerFunction){
                if(const QObject* owner = m_keyOwnerFunction(current.first))
                    return owner;
            }else if(m_valueOwnerFunction){
                if(const QObject* owner = m_valueOwnerFunction(current.second))
                    return owner;
            }else if(m_keyNestedContainerAccess){
                if(const QObject* owner = m_keyNestedContainerAccess->getOwner(current.first))
                    return owner;
            }else if(m_valueNestedContainerAccess){
                if(const QObject* owner = m_valueNestedContainerAccess->getOwner(current.second))
                    return owner;
            }
        }
    }
    return nullptr;
}

bool AutoMapAccess::hasOwnerFunction(){
    if(m_keyOwnerFunction && !(keyType() & PointersMask))
        return true;
    if(m_valueOwnerFunction && !(valueType() & PointersMask))
        return true;
    if(!(keyType() & PointersMask) && m_keyNestedContainerAccess && m_keyNestedContainerAccess->hasOwnerFunction())
        return true;
    if(!(valueType() & PointersMask) && m_valueNestedContainerAccess && m_valueNestedContainerAccess->hasOwnerFunction())
        return true;
    return false;
}

qsizetype AutoMapAccess::size(JNIEnv *,const void* container){
    return size(container);
}

qsizetype AutoMapAccess::size(const void* container){
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        return d->size;
    }
    return 0;
}

void AutoMapAccess::insert(void* container, const void* key, const void* value){
    insertOrAssign(detach(*reinterpret_cast<MapDataPointer*>(container)), key, value);
}

void AutoMapAccess::insert(JNIEnv *env, const ContainerInfo& container, jobject key, jobject value){
    jvalue jv;
    jv.l = key;
    void* akey = nullptr;
    QtJambiScope scope;
    if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
        insertOrAssign(detach(*reinterpret_cast<MapDataPointer*>(container.container)), akey, env, value);
    }
}

jboolean AutoMapAccess::contains(JNIEnv *env,const void* container, jobject key)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        jvalue jv;
        jv.l = key;
        void* akey = nullptr;
        QtJambiScope scope;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            auto i = find(*d, akey);
            return i != end(*d);
        }
    }
    return false;
}

bool AutoMapAccess::contains(const void* container, const void* key)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        auto i = find(*d, key);
        return i != end(*d);
    }
    return false;
}

jobject AutoMapAccess::begin(JNIEnv * env, const ExtendedContainerInfo& container)
{
    iterator iter = begin(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoMapAccess::end(JNIEnv * env, const ExtendedContainerInfo& container)
{
    iterator iter = end(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoMapAccess::find(JNIEnv * env, const ExtendedContainerInfo& container, jobject key)
{
    if(MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container.container)){
        jvalue jv;
        jv.l = key;
        QtJambiScope scope;
        void* akey = nullptr;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            detach(d);
            iterator iter(find(*d, akey), m_offset1, m_offset2);
            return createIterator(env, ContainerIterator(std::move(iter), this, container));
        }
    }
    return end(env, container);
}

jobject AutoMapAccess::keyBegin(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    key_iterator iter = keyBegin(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoMapAccess::keyEnd(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    key_iterator iter = keyEnd(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoMapAccess::keyValueBegin(JNIEnv * env, const ExtendedContainerInfo& container)
{
    key_value_iterator iter = keyValueBegin(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoMapAccess::keyValueEnd(JNIEnv * env, const ExtendedContainerInfo& container)
{
    key_value_iterator iter = keyValueEnd(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoMapAccess::constKeyValueBegin(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    const_key_value_iterator iter = constKeyValueBegin(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoMapAccess::constKeyValueEnd(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    const_key_value_iterator iter = constKeyValueEnd(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoMapAccess::constBegin(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    const_iterator iter = begin(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoMapAccess::constEnd(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    const_iterator iter = end(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoMapAccess::constFind(JNIEnv * env, const ConstExtendedContainerInfo& container, jobject key)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container.container)){
        jvalue jv;
        jv.l = key;
        QtJambiScope scope;
        void* akey = nullptr;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            const_iterator iter(find(*d, akey), m_offset1, m_offset2);
            return createIterator(env, ContainerIterator(std::move(iter), this, container));
        }
    }
    return constEnd(env, container);
}

jobject AutoMapAccess::constLowerBound(JNIEnv * env, const ConstExtendedContainerInfo& container, jobject key)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container.container)){
        jvalue jv;
        jv.l = key;
        QtJambiScope scope;
        void* akey = nullptr;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            const_iterator iter(node_iterator(findLowerBound(*d, akey)), m_offset1, m_offset2);
            return createIterator(env, ContainerIterator(std::move(iter), this, container));
        }
    }
    return constEnd(env, container);
}

jobject AutoMapAccess::constUpperBound(JNIEnv * env, const ConstExtendedContainerInfo& container, jobject key)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container.container)){
        jvalue jv;
        jv.l = key;
        QtJambiScope scope;
        void* akey = nullptr;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            const_iterator iter(node_iterator(findUpperBound(*d, akey)), m_offset1, m_offset2);
            return createIterator(env, ContainerIterator(std::move(iter), this, container));
        }
    }
    return constEnd(env, container);
}

jobject AutoMapAccess::lowerBound(JNIEnv * env, const ExtendedContainerInfo& container, jobject key)
{
    if(MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container.container)){
        jvalue jv;
        jv.l = key;
        QtJambiScope scope;
        void* akey = nullptr;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            detach(d);
            iterator iter(node_iterator(findLowerBound(*d, akey)), m_offset1, m_offset2);
            return createIterator(env, ContainerIterator(std::move(iter), this, container));
        }
    }
    return end(env, container);
}

jobject AutoMapAccess::upperBound(JNIEnv * env, const ExtendedContainerInfo& container, jobject key)
{
    if(MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container.container)){
        jvalue jv;
        jv.l = key;
        QtJambiScope scope;
        void* akey = nullptr;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            detach(d);
            iterator iter(node_iterator(findUpperBound(*d, akey)), m_offset1, m_offset2);
            return createIterator(env, ContainerIterator(std::move(iter), this, container));
        }
    }
    return end(env, container);
}

bool AutoMapAccess::keyLessThan(JNIEnv * env, jobject key1, jobject key2)
{
    jvalue jv;
    jv.l = key1;
    QtJambiScope scope;
    void* akey1 = nullptr;
    if(m_keyExternalToInternalConverter(env, &scope, jv, akey1, jValueType::l)){
        jv.l = key2;
        void* akey2 = nullptr;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey2, jValueType::l)){
            return m_keyMetaType.compare(akey1, akey2)<0;
        }
    }
    return false;
}

void AutoMapAccess::clear(JNIEnv *, const ContainerInfo& container)
{
    clear(container.container);
}

void AutoMapAccess::clear(void* container)
{
    MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container);
    if (!d)
        return;

    if (!d.isShared())
        clear(*d);
    else
        d.reset();
}

void* AutoMapAccess::constructContainer(JNIEnv*, void* result, const ConstContainerAndAccessInfo& container) {
    return constructContainer(result, container.container);
}

void* AutoMapAccess::constructContainer(void* result)
{
    return new(result) MapDataPointer();
}

void* AutoMapAccess::constructContainer(void* result, const void* container)
{
    const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container);
    return new(result) MapDataPointer(d);
}

bool AutoMapAccess::destructContainer(void* container){
    MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container);
    if(d){
        if (!d.isShared()){
            clear(*d);
#if defined(Q_CC_MSVC)
#if _ITERATOR_DEBUG_LEVEL == 2
            std::allocator<std::_Container_proxy> _Alproxy;
            _Delete_plain_internal(_Alproxy, d->_Myproxy);
#endif
#endif
        }
        d.reset();
    }
    return true;
}

qsizetype AutoMapAccess::count(JNIEnv *env, const void* container, jobject key)
{
    return contains(env, container, key) ? 1 : 0;
}

jobject AutoMapAccess::first(JNIEnv * env, const void* container)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        node_iterator iter = begin(*d);
        if(iter!=end(*d)){
            jvalue jv;
            jv.l = nullptr;
            m_valueInternalToExternalConverter(env, nullptr, iter->data(m_offset2), jv, true);
            return jv.l;
        }
    }
    return nullptr;
}

jobject AutoMapAccess::firstKey(JNIEnv *env, const void* container)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        node_iterator iter = begin(*d);
        if(iter!=end(*d)){
            jvalue jv;
            jv.l = nullptr;
            m_keyInternalToExternalConverter(env, nullptr, iter->data(m_offset1), jv, true);
            return jv.l;
        }
    }
    return nullptr;
}

jobject AutoMapAccess::last(JNIEnv * env, const void* container)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        if((*d).size==0)
            return nullptr;
        node_iterator iter = end(*d);
        --iter;
        if(iter!=end(*d)){
            jvalue jv;
            jv.l = nullptr;
            m_valueInternalToExternalConverter(env, nullptr, iter->data(m_offset2), jv, true);
            return jv.l;
        }
    }
    return nullptr;
}

jobject AutoMapAccess::lastKey(JNIEnv *env, const void* container)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        if((*d).size==0)
            return nullptr;
        node_iterator iter = end(*d);
        --iter;
        if(iter!=end(*d)){
            jvalue jv;
            jv.l = nullptr;
            m_keyInternalToExternalConverter(env, nullptr, iter->data(m_offset1), jv, true);
            return jv.l;
        }
    }
    return nullptr;
}

jobject AutoMapAccess::key(JNIEnv *env, const void* container, jobject value, jobject defaultKey)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        jvalue jv;
        jv.l = value;
        QtJambiScope scope;
        void* avalue = nullptr;
        if(m_valueExternalToInternalConverter(env, &scope, jv, avalue, jValueType::l)){
            node_iterator end1 = end(*d);
            node_iterator iter = begin(*d);
            while(iter!=end1){
                const void* value1 = iter->data(m_offset2);
                if(m_valueMetaType.equals(value1, avalue)){
                    jvalue jv;
                    jv.l = nullptr;
                    m_keyInternalToExternalConverter(env, nullptr, iter->data(m_offset1), jv, true);
                    return jv.l;
                }
                ++iter;
            }
        }
    }
    return defaultKey;
}

jobject AutoMapAccess::value(JNIEnv *env, const void* container, jobject key, jobject defaultValue)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        jvalue jv;
        jv.l = key;
        QtJambiScope scope;
        void* akey = nullptr;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            node_iterator i = find(*d, akey);
            node_iterator end1 = end(*d);
            if(i != end1){
                jvalue jv;
                jv.l = nullptr;
                m_valueInternalToExternalConverter(env, nullptr, i->data(m_offset2), jv, true);
                return jv.l;
            }
        }
    }
    return defaultValue;
}

const void* AutoMapAccess::value(const void* container, const void* key, const void* defaultValue)
{
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        node_iterator i = find(*d, key);
        node_iterator end1 = end(*d);
        if(i != end1){
            return i->data(m_offset2);
        }
    }
    return defaultValue;
}

void AutoMapAccess::assign(JNIEnv *, const ContainerInfo& container, const ConstContainerAndAccessInfo& other){
    assign(container.container, other.container);
}

void AutoMapAccess::assign(void* container, const void* other)
{
    MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container);
    const MapDataPointer& d2 = *reinterpret_cast<const MapDataPointer*>(other);
    if(!d2){
        if (!d)
            return;
        if (!d.isShared())
            clear(*d);
        else
            d.reset();
    }else if(!(d == d2)){
        // the last reference has to free the nodes before the map data is released
        if (d && !d.isShared()){
            clear(*d);
#if defined(Q_CC_MSVC)
#if _ITERATOR_DEBUG_LEVEL == 2
            std::allocator<std::_Container_proxy> _Alproxy;
            _Delete_plain_internal(_Alproxy, d->_Myproxy);
#endif
#endif
        }
        d = d2;
    }
}

jboolean AutoMapAccess::iteratorEquals(JNIEnv *, const void* ptr, AbstractSequentialConstIteratorAccess::IteratorType iteratorType, const ConstContainerAndAccessInfo& ptr2){
    if(ptr2.access->isSequentialConstIterator() && ptr2.access->isAutoAccess()){
        AbstractSequentialConstIteratorAccess::IteratorType iteratorType2 = static_cast<AbstractSequentialConstIteratorAccess*>(ptr2.access)->iteratorType();
        switch(iteratorType){
        case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
            using Iter1 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_iterator>;
            switch(iteratorType2){
            case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            default:
                break;
            }
        }break;
        case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
            using Iter1 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, iterator>;
            switch(iteratorType2){
            case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            default:
                break;
            }
        }break;
        case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
            using Iter1 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_key_value_iterator>;
            switch(iteratorType2){
            case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            default:
                break;
            }
        }break;
        case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
            using Iter1 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, key_value_iterator>;
            switch(iteratorType2){
            case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            default:
                break;
            }
        }break;
        default:
            break;
        }
    }
    return false;
}

void* AutoMapAccess::asIterator(void* iter, AbstractSequentialConstIteratorAccess::IteratorType iteratorType){
    switch(iteratorType){
    case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
        using Iterator = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_iterator>;
        return &reinterpret_cast<Iterator*>(iter)->iterator();
    }break;
    case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
        using Iterator = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, iterator>;
        return &reinterpret_cast<Iterator*>(iter)->iterator();
    }break;
    case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
        using Iterator = ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_key_value_iterator>;
        return &reinterpret_cast<Iterator*>(iter)->iterator();
    }break;
    case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
        using Iterator = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, key_value_iterator>;
        return &reinterpret_cast<Iterator*>(iter)->iterator();
    }break;
    default:
        return nullptr;
    }
}

bool AutoMapAccess::findIterator(const void* iter, AbstractSequentialConstIteratorAccess::IteratorType iteratorType, const std::type_info& typeId, void* output){
    Q_UNUSED(iter)
    Q_UNUSED(iteratorType)
    Q_UNUSED(typeId)
    Q_UNUSED(output)
    return false;
}

IsBiContainerFunction AutoMapAccess::getIsBiContainerFunction(){
    return ContainerAPI::getAsQMap;
}

bool AutoMapAccess::isMulti() const{
    return false;
}

bool AutoMapAccess::equal(const void* a, const void* b){
    const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(a);
    const MapDataPointer& d2 = *reinterpret_cast<const MapDataPointer*>(b);
    if(d==d2){
        return true;
    }
    if(!d && d2)
        return d2->size==0;
    if(!d2 && d)
        return d->size==0;
    if(d && d2 && d->size==d2->size){
        node_iterator end1 = end(*d);
        node_iterator end2 = end(*d2);
        node_iterator iter1 = begin(*d);
        node_iterator iter2 = begin(*d2);
        while(iter1!=end1 && iter2!=end2){
            const void* key1 = iter1->data(m_offset1);
            const void* key2 = iter2->data(m_offset1);
            if(!m_keyMetaType.equals(key1, key2))
                return false;
            const void* value1 = iter1->data(m_offset2);
            const void* value2 = iter2->data(m_offset2);
            if(!m_valueMetaType.equals(value1, value2))
                return false;
            ++iter1;
            ++iter2;
        }
        return true;
    }
    return false;
}

jboolean AutoMapAccess::equal(JNIEnv *env, const void* container, jobject other)
{
    void* ptr{nullptr};
    if ((*getIsBiContainerFunction())(env, other, keyMetaType(), valueMetaType(), ptr)) {
        return equal(container, ptr);
    }else{
        if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
            if(!other){
                if(d->size==0)
                    return true;
            }else if(size(env, container)==Java::Runtime::Map::size(env, other)){
                jobject jiter = QtJambiAPI::entrySetIteratorOfJavaMap(env, other);
                QtJambiScope scope;
                jvalue _value;
                void *_qvaluePtr;
                node_iterator end1 = end(*d);
                node_iterator iter1 = begin(*d);
                while(iter1!=end1 && QtJambiAPI::hasJavaIteratorNext(env, jiter)){
                    jobject entry = QtJambiAPI::nextOfJavaIterator(env, jiter);
                    _value.l = QtJambiAPI::keyOfJavaMapEntry(env, entry);
                    _qvaluePtr = nullptr;
                    if(!m_keyExternalToInternalConverter(env, &scope, _value, _qvaluePtr, jValueType::l))
                        return false;
                    const void* key = iter1->data(m_offset1);
                    if(!m_keyMetaType.equals(key, _qvaluePtr))
                        return false;
                    _value.l = QtJambiAPI::valueOfJavaMapEntry(env, entry);
                    _qvaluePtr = nullptr;
                    if(!m_valueExternalToInternalConverter(env, &scope, _value, _qvaluePtr, jValueType::l))
                        return false;
                    void* value = iter1->data(m_offset2);
                    if(!m_valueMetaType.equals(value, _qvaluePtr))
                        return false;
                    ++iter1;
                }
                return true;
            }
        }else if(!other || Java::Runtime::Map::size(env, other)==0){
            return true;
        }
        return false;
    }
}

QMetaType AutoMapAccess::registerContainer(QByteArrayView typeName)
{
    QMetaType newMetaType = QMetaType::fromName(typeName);
    if(!newMetaType.isValid()){
        QSharedPointer<AutoMapAccess> access(dynamic_cast<AutoMapAccess*>(this->clone()), &containerDisposer);
        auto kiface = m_keyMetaType.iface();
        auto viface = m_valueMetaType.iface();
        newMetaType = registerContainerMetaType(typeName,
                                       AutoMapAccess::defaultCtr,
                                       AutoMapAccess::copyCtr,
                                       AutoMapAccess::moveCtr,
                                       AutoMapAccess::dtor,
                                       (kiface->equals
                                                    || (kiface->flags & QMetaType::IsPointer)
                                                    || (kiface->flags & QMetaType::IsEnumeration))
                                                && (viface->equals
                                                    || (viface->flags & QMetaType::IsPointer)
                                                    || (viface->flags & QMetaType::IsEnumeration)) ? AutoMapAccess::equalsFn : nullptr,
                                       nullptr,
                                       (kiface->debugStream
                                                    || (kiface->flags & QMetaType::IsPointer)
                                                    || (kiface->flags & QMetaType::IsEnumeration))
                                                && (viface->debugStream
                                                    || (viface->flags & QMetaType::IsPointer)
                                                    || (viface->flags & QMetaType::IsEnumeration)) ? AutoMapAccess::debugStreamFn : nullptr,
                                       (kiface->dataStreamOut
                                                    || (kiface->flags & QMetaType::IsEnumeration))
                                                && (viface->dataStreamOut
                                                    || (viface->flags & QMetaType::IsEnumeration)) ? AutoMapAccess::dataStreamOutFn : nullptr,
                                       (kiface->dataStreamIn
                                                    || (kiface->flags & QMetaType::IsEnumeration))
                                                && (viface->dataStreamIn
                                                    || (viface->flags & QMetaType::IsEnumeration)) ? AutoMapAccess::dataStreamInFn : nullptr,
                                       nullptr,
                                       uint(sizeOf()),
                                       ushort(alignOf()),
                                       QMetaType::UnknownType,
                                       QMetaType::NeedsConstruction
                                                   | QMetaType::NeedsDestruction
#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
                                                    | QMetaType::MovableType,
#else
                                                    | QMetaType::RelocatableType,
#endif
                                       nullptr,
                                       nullptr,
                                       access);
        if(m_keyHashFunction && m_valueHashFunction){
            insertHashFunctionByMetaType(newMetaType.iface(),
                                            [access]
                                            (const void* ptr, size_t seed)->size_t{
                                                if(ptr){
                                                    size_t hashCode = seed;
                                                    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(ptr)){
                                                        node_iterator end1 = access->end(*d);
                                                        node_iterator iter = access->begin(*d);
                                                        while(iter!=end1){
                                                            const void* key = iter->data(access->m_offset1);
                                                            const void* value = iter->data(access->m_offset2);
                                                            size_t heyHash = access->m_keyHashFunction(key, 0);
                                                            size_t valueHash = access->m_valueHashFunction(value, 0);
                                                            size_t pairSeed = 0;
                                                            pairSeed = pairSeed ^ (heyHash + 0x9e3779b9 + (pairSeed << 6) + (pairSeed >> 2));
                                                            pairSeed = pairSeed ^ (valueHash + 0x9e3779b9 + (pairSeed << 6) + (pairSeed >> 2));
                                                            hashCode = hashCode + pairSeed;
                                                            ++iter;
                                                        }
                                                    }
                                                    return hashCode;
                                                }else{
                                                    return 0;
                                                }
                                            });
        }
#if QT_VERSION >= QT_VERSION_CHECK(6,11,0)
        typedef QMetaAssociation::Iterable AssociativeIterable;
#else
        typedef QAssociativeIterable AssociativeIterable;
#endif
        const QMetaType to = QMetaType::fromType<AssociativeIterable>();
        QMetaType::registerMutableViewFunction([newMetaType](void *src, void *target)->bool{
            new(target) AssociativeIterable(QMetaAssociation(createMetaAssociationInterface(newMetaType)), reinterpret_cast<void **>(src));
            return true;
        }, QMetaType(newMetaType), to);
        QMetaType::registerConverterFunction([newMetaType](const void *src, void *target)->bool{
            new(target) AssociativeIterable(QMetaAssociation(createMetaAssociationInterface(newMetaType)), reinterpret_cast<void const*const*>(src));
            return true;
        }, QMetaType(newMetaType), to);
    }else{
        registerContainerAccess(newMetaType, this);
    }
    return newMetaType;
}

QtMetaContainerPrivate::QMetaAssociationInterface* AutoMapAccess::createMetaAssociationInterface(QMetaType newMetaType){
    using namespace QtMetaContainerPrivate;
    QMetaAssociationInterface* metaAssociationInterface{nullptr};
    QtJambiStorage* storage = getQtJambiStorage();
    {
        QReadLocker locker(storage->lock());
        if(storage->metaAssociationsByMetaType().contains(newMetaType.iface()))
            return &storage->metaAssociationsByMetaType()[newMetaType.iface()];
    }
    {
        QWriteLocker locker(storage->lock());
        metaAssociationInterface = &storage->metaAssociationsByMetaType()[newMetaType.iface()];
    }
    QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
    metaAssociationInterface->keyMetaType = access->m_keyMetaType.iface();
    metaAssociationInterface->mappedMetaType = access->m_valueMetaType.iface();
    metaAssociationInterface->iteratorCapabilities = InputCapability | ForwardCapability;
    metaAssociationInterface->sizeFn = [](const void *c) -> qsizetype {
        if(!c)
            return 0;
        const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(c);
        return !d ? 0 : d->size;
    };

    metaAssociationInterface->clearFn = qtjambi_function_pointer<16,void(void *)>([newMetaType](void *c) {
        if(!c)
            return;
        QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
        if(!access)
            return;
        access->clear(c);
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->createIteratorFn = qtjambi_function_pointer<16,void*(void *,QMetaContainerInterface::Position)>(
        [newMetaType](void *c, QMetaContainerInterface::Position p) -> void* {
            if(!c)
                return nullptr;
            QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
            if(!access)
                return nullptr;
            switch (p) {
            case QMetaContainerInterface::AtBegin:
                return new extended_iterator(c, access, access->begin(access->detach(*reinterpret_cast<MapDataPointer*>(c))));
            default:
                return new extended_iterator(c, access, access->end(access->detach(*reinterpret_cast<MapDataPointer*>(c))));
            }
            return nullptr;
        }, size_t(newMetaType.iface()));
    metaAssociationInterface->destroyConstIteratorFn = [](const void *i) {
        delete static_cast<const extended_iterator *>(i);
    };
    metaAssociationInterface->compareConstIteratorFn = [](const void *i, const void *j) {
        return *static_cast<const extended_iterator *>(i) == *static_cast<const extended_iterator *>(j);
    };
    metaAssociationInterface->copyConstIteratorFn = [](void *i, const void *j) {
        *static_cast<extended_iterator *>(i) = *static_cast<const extended_iterator *>(j);
    };
    metaAssociationInterface->advanceConstIteratorFn = [](void *i, qsizetype step) {
        extended_iterator& it = *reinterpret_cast<extended_iterator*>(i);
        if(step>0){
            for(;step>0; --step)
                ++it;
        }
    };
    metaAssociationInterface->diffConstIteratorFn = [](const void *i, const void *j) -> qsizetype {
        extended_iterator it = *reinterpret_cast<const extended_iterator*>(i);
        extended_iterator jt = *reinterpret_cast<const extended_iterator*>(j);
        const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(it.container);
        extended_iterator end(it.container, it.access, d ? it.access->end(*d) : node_iterator{nullptr});
        if(it==jt || it==end)
            return 0;
        int counter = 0;
        while(it!=jt){
            ++counter;
            ++it;
            if(it==end && jt!=end)
                return 0;
        }
        return counter;
    };
    metaAssociationInterface->createConstIteratorFn = qtjambi_function_pointer<16,void*(const void *,QMetaContainerInterface::Position)>(
        [newMetaType](const void *c, QMetaContainerInterface::Position p) -> void* {
            if(!c)
                return nullptr;
            QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
            if(!access)
                return nullptr;
            const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(c);
            if(d){
                switch (p) {
                case QMetaContainerInterface::AtBegin:
                    return new extended_iterator(c, access, access->begin(*d));
                default:
                    return new extended_iterator(c, access, access->end(*d));
                }
            }
            return new extended_iterator(c, access);
        }, size_t(newMetaType.iface())
        );
    metaAssociationInterface->destroyIteratorFn = metaAssociationInterface->destroyConstIteratorFn;
    metaAssociationInterface->compareIteratorFn = metaAssociationInterface->compareConstIteratorFn;
    metaAssociationInterface->copyIteratorFn = metaAssociationInterface->copyConstIteratorFn;
    metaAssociationInterface->advanceIteratorFn = metaAssociationInterface->advanceConstIteratorFn;
    metaAssociationInterface->diffIteratorFn = metaAssociationInterface->diffConstIteratorFn;
    metaAssociationInterface->insertKeyFn = qtjambi_function_pointer<16,void(void *, const void *)>([newMetaType](void *c, const void *k) {
        if(!c)
            return;
        QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
        if(!access)
            return;
        access->detach(*reinterpret_cast<MapDataPointer*>(c));
        MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(c);
        access->insertOrAssign(*d, k, nullptr);
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->removeKeyFn = qtjambi_function_pointer<16,void(void *, const void *)>([newMetaType](void *c, const void *k) {
        if(!c)
            return;
        QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
        if(!access)
            return;
        access->detach(*reinterpret_cast<MapDataPointer*>(c));
        MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(c);
        if(!d.isShared()){
            access->erase(*d, k);
        }else{
            MapData *newData = access->createMapData();
            access->copyIfNotEquivalentTo(*newData, *d, k);
            d.reset(newData);
        }
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->containsKeyFn = qtjambi_function_pointer<16,bool(const void *, const void*)>([newMetaType](const void *c, const void* k) -> bool {
        if(!c)
            return false;
        QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
        const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(c);
        auto i = access->find(*d, k);
        return i != access->end(*d);
        return false;
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->mappedAtKeyFn = access->isMulti() ? QMetaAssociationInterface::MappedAtKeyFn(nullptr) : qtjambi_function_pointer<16,void(const void *, const void *, void *)>([newMetaType](const void *c, const void *k, void *r) {
        if(!c)
            return;
        QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
        if(!access)
            return;
        const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(c);
        node_iterator i = access->find(*d, k);
        node_iterator end1 = access->end(*d);
        if(i != end1){
            access->m_valueMetaType.destruct(r);
            access->m_valueMetaType.construct(r, i->data(access->m_offset2));
        }
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->setMappedAtKeyFn = access->isMulti() ? QMetaAssociationInterface::SetMappedAtKeyFn(nullptr) : qtjambi_function_pointer<16,void(void *, const void *, const void *)>([newMetaType](void *c, const void *k, const void *r) {
        if(!c)
            return;
        QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
        if(!access)
            return;
        access->insertOrAssign(access->detach(*reinterpret_cast<MapDataPointer*>(c)), k, r);
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->createIteratorAtKeyFn = qtjambi_function_pointer<16,void*(void *, const void *)>([newMetaType](void *c, const void *k) ->void* {
        if(!c)
            return nullptr;
        QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
        if(!access)
            return nullptr;
        return new extended_iterator(c, access, access->find(access->detach(*reinterpret_cast<MapDataPointer*>(c)), k));
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->createConstIteratorAtKeyFn = qtjambi_function_pointer<16,void*(const void *, const void *)>([newMetaType](const void *c, const void *k) ->void* {
        if(!c)
            return nullptr;
        QSharedPointer<class AutoMapAccess> access = getMapAccess(newMetaType.iface());
        if(!access)
            return nullptr;
        const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(c);
        return new extended_iterator(c, access, access->find(*d, k));
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->keyAtIteratorFn = [](const void *i, void *k) {
        const extended_iterator* it = reinterpret_cast<const extended_iterator*>(i);
        it->access->m_keyMetaType.destruct(k);
        it->access->m_keyMetaType.construct(k, (*it)->data(it->access->m_offset1));
    };
    metaAssociationInterface->keyAtConstIteratorFn = metaAssociationInterface->keyAtIteratorFn;
    metaAssociationInterface->mappedAtIteratorFn = [](const void *i, void *k) {
        const extended_iterator* it = reinterpret_cast<const extended_iterator*>(i);
        it->access->m_valueMetaType.destruct(k);
        it->access->m_valueMetaType.construct(k, (*it)->data(it->access->m_offset2));
    };
    metaAssociationInterface->mappedAtConstIteratorFn = metaAssociationInterface->mappedAtIteratorFn;
    metaAssociationInterface->setMappedAtIteratorFn = [](const void *i, const void *v) {
        const extended_iterator* it = reinterpret_cast<const extended_iterator*>(i);
        it->access->m_valueMetaType.destruct((*it)->data(it->access->m_offset2));
        it->access->m_valueMetaType.construct((*it)->data(it->access->m_offset2), v);
    };
    metaAssociationInterface->eraseKeyAtIteratorFn = [](void *c, const void *i) {
        const extended_iterator* it = reinterpret_cast<const extended_iterator*>(i);
        it->access->erase(it->access->detach(*reinterpret_cast<MapDataPointer*>(c)), it);
    };
    return metaAssociationInterface;
}

ContainerAndAccessInfo AutoMapAccess::keys(JNIEnv *env, const ConstContainerInfo& container)
{
    ContainerAndAccessInfo result;
    AbstractListAccess* listAccess{nullptr};
    {
        auto containerAccess = createContainerAccess(SequentialContainerType::QList, m_keyMetaType);
        if(containerAccess && containerAccess->isList())
            listAccess = static_cast<AbstractListAccess*>(containerAccess);
        else{
            containerAccess = createContainerAccess(
                env,
                SequentialContainerType::QList,
                m_keyMetaType,
                m_keyMetaType.alignOf(),
                m_keyMetaType.sizeOf(),
                AbstractContainerAccess::isPointerType(m_keyMetaType),
                m_keyHashFunction,
                m_keyInternalToExternalConverter,
                m_keyExternalToInternalConverter,
                m_keyNestedContainerAccess,
                m_keyOwnerFunction
                );
            if(containerAccess && containerAccess->isList())
                listAccess = static_cast<AbstractListAccess*>(containerAccess);
        }
    }
    if(listAccess){
        result.container = listAccess->createContainer();
        result.object = ContainerAPI::objectFromQList(env, result.container, listAccess);
        result.access = listAccess;
        qsizetype idx = listAccess->size(env, result.container);
        if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container.container)){
            listAccess->reserve(env, result, d->size);
            node_iterator end1 = end(*d);
            node_iterator iter1 = begin(*d);
            jvalue jv;
            while(iter1!=end1){
                jv.l = nullptr;
                if(listAccess->append(result.container, iter1->data(m_offset1))){
                    idx++;
                }else{
                    m_keyInternalToExternalConverter(env, nullptr, iter1->data(m_offset1), jv, true);
                    listAccess->insert(env, result, idx++, 1, jv.l);
                }
                ++iter1;
            }
        }
    }
    return result;
}

ContainerAndAccessInfo AutoMapAccess::keys(JNIEnv *env, const ConstContainerInfo& container, jobject value)
{
    ContainerAndAccessInfo result;
    AbstractListAccess* listAccess{nullptr};
    {
        auto containerAccess = createContainerAccess(SequentialContainerType::QList, m_keyMetaType);
        if(containerAccess && containerAccess->isList())
            listAccess = static_cast<AbstractListAccess*>(containerAccess);
        else{
            containerAccess = createContainerAccess(
                env,
                SequentialContainerType::QList,
                m_keyMetaType,
                m_keyMetaType.alignOf(),
                m_keyMetaType.sizeOf(),
                AbstractContainerAccess::isPointerType(m_keyMetaType),
                m_keyHashFunction,
                m_keyInternalToExternalConverter,
                m_keyExternalToInternalConverter,
                m_keyNestedContainerAccess,
                m_keyOwnerFunction
                );
            if(containerAccess && containerAccess->isList())
                listAccess = static_cast<AbstractListAccess*>(containerAccess);
        }
    }
    if(listAccess){
        result.container = listAccess->createContainer();
        result.object = ContainerAPI::objectFromQList(env, result.container, listAccess);
        result.access = listAccess;
        QtJambiScope scope;
        jvalue _value;
        void *_qvaluePtr;
        _value.l = value;
        _qvaluePtr = nullptr;
        qsizetype idx = listAccess->size(env, result.container);
        if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container.container)){
            if(m_valueExternalToInternalConverter(env, &scope, _value, _qvaluePtr, jValueType::l)){
                listAccess->reserve(env, result, d->size);
                node_iterator end1 = end(*d);
                node_iterator iter1 = begin(*d);
                jvalue jv;
                while(iter1!=end1){
                    if(m_valueMetaType.equals(_qvaluePtr, iter1->data(m_offset2))){
                        if(listAccess->append(result.container, iter1->data(m_offset1))){
                            idx++;
                        }else{
                            jv.l = nullptr;
                            m_keyInternalToExternalConverter(env, nullptr, iter1->data(m_offset1), jv, true);
                            listAccess->insert(env, result, idx++, 1, jv.l);
                        }
                    }
                    ++iter1;
                }
            }
        }
    }
    return result;
}

qsizetype AutoMapAccess::remove(JNIEnv *env, const ContainerInfo& container, jobject key)
{
    qsizetype n = 0;
    jvalue jv;
    jv.l = key;
    QtJambiScope scope;
    void* akey = nullptr;
    if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
        if(MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container.container)){
            if(!d.isShared()){
                n = erase(*d, akey);
            }else{
                MapData *newData = createMapData();
                n = copyIfNotEquivalentTo(*newData, *d, akey);
                d.reset(newData);
            }
        }
    }
    return n;
}

jobject AutoMapAccess::take(JNIEnv *env, const ContainerInfo& container, jobject key)
{
    jvalue jv;
    jv.l = key;
    QtJambiScope scope;
    void* akey = nullptr;
    MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container.container);
    if (!d)
        return {};
    if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
        const MapDataPointer copy = d.isShared() ? d : MapDataPointer();
        MapData& data = detach(d);
        node_iterator node = find(data, akey);
        if (node!=end(data)) {
            jvalue jv;
            jv.l = nullptr;
            m_valueInternalToExternalConverter(env, nullptr, node->data(m_offset2), jv, true);
            erase(*d, node);
            return jv.l;
        }
    }
    return nullptr;
}

ContainerAndAccessInfo AutoMapAccess::values(JNIEnv *env, const ConstContainerInfo& container)
{
    ContainerAndAccessInfo result;
    AbstractListAccess* listAccess{nullptr};
    {
        auto containerAccess = createContainerAccess(SequentialContainerType::QList, m_valueMetaType);
        if(containerAccess && containerAccess->isList())
            listAccess = static_cast<AbstractListAccess*>(containerAccess);
        else{
            containerAccess = createContainerAccess(
                env,
                SequentialContainerType::QList,
                m_valueMetaType,
                m_valueMetaType.alignOf(),
                m_valueMetaType.sizeOf(),
                AbstractContainerAccess::isPointerType(m_valueMetaType),
                m_valueHashFunction,
                m_valueInternalToExternalConverter,
                m_valueExternalToInternalConverter,
                m_valueNestedContainerAccess,
                m_valueOwnerFunction
                );
            if(containerAccess && containerAccess->isList())
                listAccess = static_cast<AbstractListAccess*>(containerAccess);
        }
    }
    if(listAccess){
        result.container = listAccess->createContainer();
        result.object = ContainerAPI::objectFromQList(env, result.container, listAccess);
        result.access = listAccess;
        qsizetype idx = listAccess->size(env, result.container);
        if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container.container)){
            node_iterator end1 = end(*d);
            node_iterator iter1 = begin(*d);
            jvalue jv;
            jv.l = nullptr;
            while(iter1!=end1){
                if(listAccess->append(result.container, iter1->data(m_offset2))){
                    idx++;
                }else{
                    m_valueInternalToExternalConverter(env, nullptr, iter1->data(m_offset2), jv, true);
                    listAccess->insert(env, result, idx++, 1, jv.l);
                }
                ++iter1;
            }
        }
    }
    return result;
}

jobject AutoMapAccess::createIterator(JNIEnv * env, ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_iterator>&& iter)
{
    using Iter = std::remove_reference_t<decltype(iter)>;
    return QtJambiAPI::convertMapIteratorToJavaObject(env,
                                                      new Iter(std::move(iter)),
                                                      &QtJambiAPI::deletePointer<Iter>,
                                                      new AutoAssociativeConstIteratorAccess<AutoMapAccess,ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_iterator>>(m_valueInternalToExternalConverter,m_keyInternalToExternalConverter,m_keyMetaType,m_valueMetaType));
}

jobject AutoMapAccess::createIterator(JNIEnv * env, ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, iterator>&& iter)
{
    using Iter = std::remove_reference_t<decltype(iter)>;
    QSharedPointer<QtJambiLink> link = iter.storage().link();
    return QtJambiPrivate::convertMapIteratorToJavaObject(env, link,
                                                          new Iter(std::move(iter)),
                                                          &QtJambiAPI::deletePointer<Iter>,
                                                          new AutoAssociativeIteratorAccess<AutoMapAccess,ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, iterator>>(m_valueInternalToExternalConverter,m_valueExternalToInternalConverter,m_keyInternalToExternalConverter,m_keyMetaType,m_valueMetaType));
}

jobject AutoMapAccess::createIterator(JNIEnv * env, ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, key_value_iterator>&& iter)
{
    using Iter = std::remove_reference_t<decltype(iter)>;
    QSharedPointer<QtJambiLink> link = iter.storage().link();
    return QtJambiPrivate::convertMapKeyValueIteratorToJavaObject(env, link,
                                                                  new Iter(std::move(iter)),
                                                                  &QtJambiAPI::deletePointer<Iter>,
                                                                  new AutoAssociativeIteratorAccess<AutoMapAccess,ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoMapAccess>, key_value_iterator>,AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator>(m_valueInternalToExternalConverter,m_valueExternalToInternalConverter,m_keyInternalToExternalConverter,m_keyMetaType,m_valueMetaType));
}

jobject AutoMapAccess::createIterator(JNIEnv * env, ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_key_value_iterator>&& iter)
{
    using Iter = std::remove_reference_t<decltype(iter)>;
    return QtJambiAPI::convertMapKeyValueIteratorToJavaObject(env,
                                                              new Iter(std::move(iter)),
                                                              &QtJambiAPI::deletePointer<Iter>,
                                                              new AutoAssociativeConstIteratorAccess<AutoMapAccess,ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, const_key_value_iterator>,AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator>(m_valueInternalToExternalConverter,m_keyInternalToExternalConverter,m_keyMetaType,m_valueMetaType));
}

jobject AutoMapAccess::createIterator(JNIEnv * env, ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, key_iterator>&& iter)
{
    using Iter = std::remove_reference_t<decltype(iter)>;
    return QtJambiAPI::convertMapKeyIteratorToJavaObject(env,
                                                         new Iter(std::move(iter)),
                                                         &QtJambiAPI::deletePointer<Iter>,
                                                         new AutoAssociativeConstIteratorAccess<AutoMapAccess,ContainerIterator<QtJambiPrivate::ContainerClone<AutoMapAccess>, key_iterator>,AbstractSequentialConstIteratorAccess::IteratorType::key_iterator>(m_valueInternalToExternalConverter,m_keyInternalToExternalConverter,m_keyMetaType,m_valueMetaType));
}

size_t AutoMapAccess::sizeOf() const {
    return sizeof(QMap<char,char>);
}

size_t AutoMapAccess::alignOf() const{
    return alignof(QMap<char,char>);
}

bool AutoMapAccess::isDetached(const void* container){
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        return !d.isShared();
    }
    return true;
}

void AutoMapAccess::detach(const ContainerInfo& container){
    if(MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container.container)){
        detach(d);
    }
}

bool AutoMapAccess::isSharedWith(const void* container, const void* container2){
    if(const MapDataPointer& d = *reinterpret_cast<const MapDataPointer*>(container)){
        if(const MapDataPointer& d2 = *reinterpret_cast<const MapDataPointer*>(container2)){
            return d.data()==d2.data();
        }
    }
    return false;
}

void AutoMapAccess::swap(JNIEnv *, const ContainerInfo& container, const ContainerAndAccessInfo& container2){
    MapDataPointer& d = *reinterpret_cast<MapDataPointer*>(container.container);
    MapDataPointer& d2 = *reinterpret_cast<MapDataPointer*>(container2.container);
    d.swap(d2);
}

KeyPointerRCAutoMapAccess::KeyPointerRCAutoMapAccess(KeyPointerRCAutoMapAccess& other)
    : AutoMapAccess(other), ReferenceCountingSetContainer() {}

AbstractReferenceCountingContainer* KeyPointerRCAutoMapAccess::asRC() {return this;}

KeyPointerRCAutoMapAccess* KeyPointerRCAutoMapAccess::clone(){
    return new KeyPointerRCAutoMapAccess(*this);
}

void KeyPointerRCAutoMapAccess::updateRC(JNIEnv * env, const ContainerInfo& container){
    JniLocalFrame frame(env, 200);
    jobject set = Java::Runtime::HashSet::newInstance(env);
    auto iterator = constKeyValueIterator(container.container);
    while(iterator->hasNext()){
        const void* content = iterator->next().first;
        jobject obj{nullptr};
        switch(keyType()){
        case PointerToQObject:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(reinterpret_cast<const QObject*>(content))){
                obj = link->getJavaObjectLocalRef(env);
            }
            break;
        case FunctionPointer:
            if(const std::type_info* typeId = getTypeByMetaType(keyMetaType())){
                if(FunctionalResolver resolver = registeredFunctionalResolver(*typeId)){
                    bool success = false;
                    obj = resolver(env, content, &success);
                    break;
                }
            }
            Q_FALLTHROUGH();
        case Pointer:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(content)){
                obj = link->getJavaObjectLocalRef(env);
            }
            break;
        default:
            break;
        }
        if(obj)
            QtJambiAPI::addToJavaCollection(env, set, obj);
    }
    clearRC(env, container.object);
    addAllRC(env, container.object, set);
}

void KeyPointerRCAutoMapAccess::swap(JNIEnv * env, const ContainerInfo& container, const ContainerAndAccessInfo& container2){
    AutoMapAccess::swap(env, container, container2);
    if(KeyPointerRCAutoMapAccess* access = dynamic_cast<KeyPointerRCAutoMapAccess*>(container2.access)){
        if(access!=this)
            swapRC(env, container, container2);
    }else{
        updateRC(env, container);
    }
}

void KeyPointerRCAutoMapAccess::assign(JNIEnv * env, const ContainerInfo& container, const ConstContainerAndAccessInfo& container2){
    AutoMapAccess::assign(env, container, container2);
    if(KeyPointerRCAutoMapAccess* access = dynamic_cast<KeyPointerRCAutoMapAccess*>(container2.access)){
        if(access!=this)
            assignRC(env, container.object, container2.object);
    }else{
        updateRC(env, container);
    }
}

void KeyPointerRCAutoMapAccess::clear(JNIEnv * env, const ContainerInfo& container) {
    AutoMapAccess::clear(env, container);
    clearRC(env, container.object);
}

void KeyPointerRCAutoMapAccess::insert(JNIEnv * env, const ContainerInfo& container, jobject key, jobject value) {
    AutoMapAccess::insert(env, container, key, value);
    addUniqueRC(env, container.object, key);
}

qsizetype KeyPointerRCAutoMapAccess::remove(JNIEnv * env, const ContainerInfo& container, jobject key) {
    qsizetype result = AutoMapAccess::remove(env, container, key);
    if(result>0){
        removeRC(env, container.object, key);
    }
    return result;
}

jobject KeyPointerRCAutoMapAccess::take(JNIEnv *env, const ContainerInfo& container, jobject key) {
    jobject result = AutoMapAccess::take(env, container, key);
    removeRC(env, container.object, key);
    return result;
}

ValuePointerRCAutoMapAccess::ValuePointerRCAutoMapAccess(ValuePointerRCAutoMapAccess& other)
    : AutoMapAccess(other), ReferenceCountingSetContainer() {}

AbstractReferenceCountingContainer* ValuePointerRCAutoMapAccess::asRC() {return this;}

ValuePointerRCAutoMapAccess* ValuePointerRCAutoMapAccess::clone(){
    return new ValuePointerRCAutoMapAccess(*this);
}

void ValuePointerRCAutoMapAccess::updateRC(JNIEnv * env, const ContainerInfo& container){
    JniLocalFrame frame(env, 200);
    jobject set = Java::Runtime::HashSet::newInstance(env);
    auto iterator = constKeyValueIterator(container.container);
    while(iterator->hasNext()){
        const void* content = iterator->next().second;
        jobject obj{nullptr};
        switch(valueType()){
        case PointerToQObject:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(reinterpret_cast<const QObject*>(content))){
                obj = link->getJavaObjectLocalRef(env);
            }
            break;
        case FunctionPointer:
            if(const std::type_info* typeId = getTypeByMetaType(valueMetaType())){
                if(FunctionalResolver resolver = registeredFunctionalResolver(*typeId)){
                    bool success = false;
                    obj = resolver(env, content, &success);
                    break;
                }
            }
            Q_FALLTHROUGH();
        case Pointer:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(content)){
                obj = link->getJavaObjectLocalRef(env);
            }
            break;
        default:
            break;
        }
        if(obj)
            QtJambiAPI::addToJavaCollection(env, set, obj);
    }
    clearRC(env, container.object);
    addAllRC(env, container.object, set);
}

void ValuePointerRCAutoMapAccess::swap(JNIEnv * env, const ContainerInfo& container, const ContainerAndAccessInfo& container2){
    AutoMapAccess::swap(env, container, container2);
    if(ValuePointerRCAutoMapAccess* access = dynamic_cast<ValuePointerRCAutoMapAccess*>(container2.access)){
        if(access!=this)
            swapRC(env, container, container2);
    }else{
        updateRC(env, container);
    }
}

void ValuePointerRCAutoMapAccess::assign(JNIEnv * env, const ContainerInfo& container, const ConstContainerAndAccessInfo& container2){
    AutoMapAccess::assign(env, container, container2);
    if(ValuePointerRCAutoMapAccess* access = dynamic_cast<ValuePointerRCAutoMapAccess*>(container2.access)){
        if(access!=this)
            assignRC(env, container.object, container2.object);
    }else{
        updateRC(env, container);
    }
}

void ValuePointerRCAutoMapAccess::clear(JNIEnv * env, const ContainerInfo& container) {
    AutoMapAccess::clear(env, container);
    clearRC(env, container.object);
}

void ValuePointerRCAutoMapAccess::insert(JNIEnv * env, const ContainerInfo& container, jobject key, jobject value) {
    jobject oldValue = AutoMapAccess::value(env, container.container, key, nullptr);
    AutoMapAccess::insert(env, container, key, value);
    removeRC(env, container.object, oldValue);
    addRC(env, container.object, value);
}

qsizetype ValuePointerRCAutoMapAccess::remove(JNIEnv * env, const ContainerInfo& container, jobject key) {
    jobject oldValue = AutoMapAccess::value(env, container.container, key, nullptr);
    qsizetype result = AutoMapAccess::remove(env, container, key);
    if(result>0){
        removeRC(env, container.object, oldValue);
    }
    return result;
}

jobject ValuePointerRCAutoMapAccess::take(JNIEnv *env, const ContainerInfo& container, jobject key) {
    jobject result = AutoMapAccess::take(env, container, key);
    removeRC(env, container.object, result);
    return result;
}

PointersRCAutoMapAccess::PointersRCAutoMapAccess(PointersRCAutoMapAccess& other)
    : AutoMapAccess(other), ReferenceCountingMapContainer(other) {}

AbstractReferenceCountingContainer* PointersRCAutoMapAccess::asRC() {return this;}

PointersRCAutoMapAccess* PointersRCAutoMapAccess::clone(){
    return new PointersRCAutoMapAccess(*this);
}

void PointersRCAutoMapAccess::updateRC(JNIEnv * env, const ContainerInfo& container){
    JniLocalFrame frame(env, 200);
    jobject map = Java::Runtime::HashMap::newInstance(env, 0);
    auto iterator = constKeyValueIterator(container.container);
    while(iterator->hasNext()){
        auto content = iterator->next();
        jobject key{nullptr};
        switch(keyType()){
        case PointerToQObject:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(reinterpret_cast<const QObject*>(content.first))){
                key = link->getJavaObjectLocalRef(env);
            }
            break;
        case FunctionPointer:
            if(const std::type_info* typeId = getTypeByMetaType(keyMetaType())){
                if(FunctionalResolver resolver = registeredFunctionalResolver(*typeId)){
                    bool success = false;
                    key = resolver(env, content.first, &success);
                    break;
                }
            }
            Q_FALLTHROUGH();
        case Pointer:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(content.first)){
                key = link->getJavaObjectLocalRef(env);
            }
            break;
        default:
            break;
        }
        jobject value{nullptr};
        switch(valueType()){
        case PointerToQObject:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(reinterpret_cast<const QObject*>(content.second))){
                value = link->getJavaObjectLocalRef(env);
            }
            break;
        case FunctionPointer:
            if(const std::type_info* typeId = getTypeByMetaType(valueMetaType())){
                if(FunctionalResolver resolver = registeredFunctionalResolver(*typeId)){
                    bool success = false;
                    value = resolver(env, content.second, &success);
                    break;
                }
            }
            Q_FALLTHROUGH();
        case Pointer:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(content.second)){
                value = link->getJavaObjectLocalRef(env);
            }
            break;
        default:
            break;
        }
        Java::Runtime::Map::put(env, map, key, value);
    }
    clearRC(env, container.object);
    putAllRC(env, container.object, map);
}

void PointersRCAutoMapAccess::swap(JNIEnv * env, const ContainerInfo& container, const ContainerAndAccessInfo& container2){
    AutoMapAccess::swap(env, container, container2);
    if(PointersRCAutoMapAccess* access = dynamic_cast<PointersRCAutoMapAccess*>(container2.access)){
        if(access!=this)
            swapRC(env, container, container2);
    }else{
        updateRC(env, container);
    }
}

void PointersRCAutoMapAccess::assign(JNIEnv * env, const ContainerInfo& container, const ConstContainerAndAccessInfo& container2){
    AutoMapAccess::assign(env, container, container2);
    if(PointersRCAutoMapAccess* access = dynamic_cast<PointersRCAutoMapAccess*>(container2.access)){
        if(access!=this)
            assignRC(env, container.object, container2.object);
    }else{
        updateRC(env, container);
    }
}

void PointersRCAutoMapAccess::clear(JNIEnv * env, const ContainerInfo& container) {
    AutoMapAccess::clear(env, container);
    clearRC(env, container.object);
}

void PointersRCAutoMapAccess::insert(JNIEnv * env, const ContainerInfo& container, jobject key, jobject value) {
    AutoMapAccess::insert(env, container, key, value);
    putRC(env, container.object, key, value);
}

qsizetype PointersRCAutoMapAccess::remove(JNIEnv * env, const ContainerInfo& container, jobject key) {
    qsizetype result = AutoMapAccess::remove(env, container, key);
    removeRC(env, container.object, key, result);
    return result;
}

jobject PointersRCAutoMapAccess::take(JNIEnv *env, const ContainerInfo& container, jobject key) {
    jobject result = AutoMapAccess::take(env, container, key);
    removeRC(env, container.object, key);
    return result;
}

NestedPointersRCAutoMapAccess::NestedPointersRCAutoMapAccess(NestedPointersRCAutoMapAccess& other)
    : AutoMapAccess(other), ReferenceCountingSetContainer() {}

AbstractReferenceCountingContainer* NestedPointersRCAutoMapAccess::asRC() {return this;}

NestedPointersRCAutoMapAccess* NestedPointersRCAutoMapAccess::clone(){
    return new NestedPointersRCAutoMapAccess(*this);
}

void NestedPointersRCAutoMapAccess::updateRC(JNIEnv * env, const ContainerInfo& container){
    if(size(env, container.container)==0){
        clearRC(env, container.object);
    }else{
        JniLocalFrame frame(env, 200);
        jobject set = Java::Runtime::HashSet::newInstance(env);
        auto access1 = keyNestedContainerAccess();
        auto access2 = valueNestedContainerAccess();
        auto iterator = constKeyValueIterator(container.container);
        while(iterator->hasNext()){
            auto current = iterator->next();
            unfoldAndAddContainer(env, set, current.first, keyType(), keyMetaType(), access1);
            unfoldAndAddContainer(env, set, current.second, valueType(), valueMetaType(), access2);
        }
        if(access1)
            access1->dispose();
        if(access2)
            access2->dispose();
        addAllRC(env, container.object, set);
    }
}

void NestedPointersRCAutoMapAccess::swap(JNIEnv * env, const ContainerInfo& container, const ContainerAndAccessInfo& container2){
    AutoMapAccess::swap(env, container, container2);
    if(NestedPointersRCAutoMapAccess* access = dynamic_cast<NestedPointersRCAutoMapAccess*>(container2.access)){
        if(access!=this)
            swapRC(env, container, container2);
    }else{
        updateRC(env, container);
    }
}

void NestedPointersRCAutoMapAccess::assign(JNIEnv * env, const ContainerInfo& container, const ConstContainerAndAccessInfo& container2){
    AutoMapAccess::assign(env, container, container2);
    if(NestedPointersRCAutoMapAccess* access = dynamic_cast<NestedPointersRCAutoMapAccess*>(container2.access)){
        if(access!=this)
            assignRC(env, container.object, container2.object);
    }else{
        updateRC(env, container);
    }
}

void NestedPointersRCAutoMapAccess::clear(JNIEnv * env, const ContainerInfo& container) {
    AutoMapAccess::clear(env, container);
    clearRC(env, container.object);
}

void NestedPointersRCAutoMapAccess::insert(JNIEnv * env, const ContainerInfo& container, jobject key, jobject value) {
    AutoMapAccess::insert(env, container, key, value);
    addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
    addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), value);
}

qsizetype NestedPointersRCAutoMapAccess::remove(JNIEnv * env, const ContainerInfo& container, jobject key) {
    qsizetype result = AutoMapAccess::remove(env, container, key);
    if(result>0){
        updateRC(env, container);
    }
    return result;
}

jobject NestedPointersRCAutoMapAccess::take(JNIEnv *env, const ContainerInfo& container, jobject key) {
    jobject result = AutoMapAccess::take(env, container, key);
    updateRC(env, container);
    return result;
}

template QTJAMBI_EXPORT QMapAccess<qint32,qint32>* QMapAccess<qint32,qint32>::newInstance();
template QTJAMBI_EXPORT QMapAccess<qint32,QVariant>* QMapAccess<qint32,QVariant>::newInstance();
template QTJAMBI_EXPORT QMapAccess<QString,QString>* QMapAccess<QString,QString>::newInstance();
template QTJAMBI_EXPORT QMapAccess<QString,QVariant>* QMapAccess<QString,QVariant>::newInstance();
template QTJAMBI_EXPORT QMapAccess<QByteArray,QByteArray>* QMapAccess<QByteArray,QByteArray>::newInstance();
template QTJAMBI_EXPORT QMapAccess<QByteArray,QVariant>* QMapAccess<QByteArray,QVariant>::newInstance();

AbstractMapAccess* createMapAccess(const QMetaType& memberMetaType1, const QMetaType& memberMetaType2){
#if defined(Q_CC_MSVC) || defined(_LIBCPP_VERSION) || !defined(Q_OS_WIN)
    switch(memberMetaType1.id()){
    case QMetaType::Type::Bool:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Char:
    case QMetaType::SChar:
    case QMetaType::UChar:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Short:
    case QMetaType::UShort:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Int:
    case QMetaType::UInt:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            return QMapAccess<qint32,qint32>::newInstance();
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            return QMapAccess<qint32,QVariant>::newInstance();
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Double:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Float:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::QChar:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Char16:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Char32:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::QString:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            return QMapAccess<QString,QString>::newInstance();
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            return QMapAccess<QString,QVariant>::newInstance();
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::QByteArray:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            return QMapAccess<QByteArray,QByteArray>::newInstance();
        case QMetaType::QVariant:
            return QMapAccess<QByteArray,QVariant>::newInstance();
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::QVariant:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::QObjectStar:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    default:
        break;
    }
#else
    Q_UNUSED(memberMetaType1)
    Q_UNUSED(memberMetaType2)
#endif
    return nullptr;
}