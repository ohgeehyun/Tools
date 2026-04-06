#pragma once

//	Shared Pointer type
#define ASE_DECLARE_INSTANCE(CLASS)										\
protected:																\
	std::shared_ptr<CLASS> m_p##CLASS{};								\
public:																	\
	std::shared_ptr<CLASS> get##CLASS()									\
	{																	\
		static std::recursive_mutex lock_;								\
		std::lock_guard<std::recursive_mutex>	lock(lock_);			\
		if (!m_p##CLASS)												\
		{																\
			m_p##CLASS = std::make_shared<CLASS>();						\
			if (!m_p##CLASS)											\
				throw std::bad_alloc();									\
		}																\
		return m_p##CLASS;												\
	}																	\
	std::shared_ptr<CLASS> pointer##CLASS() 							\
	{ 																	\
		return m_p##CLASS; 												\
	} 																	\
	void clear##CLASS() 												\
	{ 																	\
		if (m_p##CLASS) 												\
		m_p##CLASS.reset(); 											\
	} 																	\
	void set(std::shared_ptr<CLASS> s)									\
	{																	\
		m_p##CLASS = s;													\
	}


//	Pointer type
#define ASE_DECLARE_INSTANCE_PTR(CLASS)									\
private:																\
	std::shared_ptr<CLASS> m_p##CLASS{};								\
public:																	\
	std::shared_ptr<CLASS> get##CLASS()									\
	{																	\
		return m_p##CLASS;												\
	}																	\
	void clear##CLASS() 												\
	{																	\
		m_p##CLASS = nullptr;											\
	}																	\
	void set(std::shared_ptr<CLASS> s)									\
	{																	\
		m_p##CLASS = s;													\
	}

#define ASE_INSTANCE(THIS,CLASS)					THIS->get##CLASS()
#define ASE_INSTANCE_CLEAR(THIS,CLASS)				THIS->clear##CLASS()
#define ASE_INSTANCE_POINTER(THIS,CLASS)			THIS->pointer##CLASS()
#define ASE_INSTANCE_SET(THIS,CLASS)				THIS->set(CLASS);
#define ASE_REFERENCE(THIS,CLASS)					THIS.get##CLASS()

#define ASE_THIS2(CLASS1,CLASS2)					ASE_INSTANCE(ASE_THIS(CLASS1), CLASS2)
#define ASE_INSTANCE2(THIS,CLASS1,CLASS2)			ASE_INSTANCE(ASE_INSTANCE(THIS,CLASS1),CLASS2)
#define ASE_INSTANCE3(THIS,CLASS1,CLASS2,CLASS3)	ASE_INSTANCE(ASE_INSTANCE2(THIS,CLASS1,CLASS2),CLASS3)

#define ASE_THIS(CLASS)								get##CLASS()
#define ASE_POINTER(CLASS)							this->pointer##CLASS()
#define ASE_SET(CLASS)								this->set(CLASS);
#define ASE_CLEAR(CLASS)							this->clear##CLASS();
#define ASE_SET_MEMBER(CLASS1,CLASS2)				this->set(ASE_INSTANCE(ASE_THIS(CLASS1),CLASS2))


//#define ASE_INSTANCE_SET(THIS,s)	THIS->set(s);
//#define ASE_MEMBER(THIS,CLASS)		THIS.get##CLASS()


/*#pragma once

//	Reference type
#define ASE_DECLARE_INSTANCE(CLASS)	\
private:CLASS m_##CLASS;			\
public:auto get##CLASS() -> decltype(m_##CLASS)* { return &m_##CLASS; }; \
public:void set(CLASS& s) {}

//	Pointer type
#define ASE_DECLARE_INSTANCE_PTR(CLASS)					\
private:CLASS* m_##CLASS = nullptr;						\
public:auto get##CLASS() { return m_##CLASS; }			\
public:void set(CLASS* s) { m_##CLASS = s; }

#define ASE_INSTANCE(THIS,CLASS)	THIS->get##CLASS()
#define ASE_MEMBER(THIS,CLASS)		THIS.get##CLASS()
#define ASE_THIS(CLASS)				get##CLASS()
#define ASE_INSTANCE_SET(THIS,s)	THIS->set(s);
#define ASE_THIS_SET(s)				this->set(s);

//#define ASE_INSTANCE2(THIS,CLASS1,CLASS2)	ASE_INSTANCE(ASE_INSTANCE(THIS,CLASS1),CLASS2)
*/